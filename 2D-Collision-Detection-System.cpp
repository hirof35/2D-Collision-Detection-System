#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <cmath>
#include <iomanip>
#include <limits>

using namespace std;

// 点構造体
struct Point {
    double x, y;
    Point(double x = 0, double y = 0) : x(x), y(y) {}
};

// 基底クラス：図形
class Shape {
public:
    virtual ~Shape() = default;
    virtual string getType() const = 0;
    virtual void display() const = 0;
    virtual void save(ofstream& ofs) const = 0;
    virtual bool intersects(const Shape& other) const = 0;

    // 各種図形との個別判定（オーバーロード）
    virtual bool intersectsPoint(const class PointShape& p) const { return false; }
    virtual bool intersectsLine(const class Line& l) const { return false; }
    virtual bool intersectsRect(const class Rect& r) const { return false; }
    virtual bool intersectsCircle(const class Circle& c) const { return false; }
};

// ---------- 点クラス ----------
class PointShape : public Shape {
private:
    Point pos;
public:
    PointShape(double x = 0, double y = 0) : pos(x, y) {}
    string getType() const override { return "点"; }
    const Point& getPos() const { return pos; }

    void display() const override {
        cout << "点: (" << pos.x << ", " << pos.y << ")" << endl;
    }

    void save(ofstream& ofs) const override {
        ofs << "Point " << pos.x << " " << pos.y << endl;
    }

    bool intersects(const Shape& other) const override {
        return other.intersectsPoint(*this);
    }

    bool intersectsPoint(const PointShape& p) const override {
        return (pos.x == p.pos.x && pos.y == p.pos.y);
    }

    bool intersectsLine(const Line& l) const override;
    bool intersectsRect(const Rect& r) const override;
    bool intersectsCircle(const Circle& c) const override;
};

// ---------- 線分クラス ----------
class Line : public Shape {
private:
    Point start, end;
    // 点が線分上にあるか判定（内部使用）
    bool onSegment(const Point& p) const {
        return (p.x <= max(start.x, end.x) && p.x >= min(start.x, end.x) &&
            p.y <= max(start.y, end.y) && p.y >= min(start.y, end.y));
    }
    // 外積
    double cross(const Point& a, const Point& b) const {
        return a.x * b.y - a.y * b.x;
    }
    double cross(const Point& o, const Point& a, const Point& b) const {
        return cross(Point(a.x - o.x, a.y - o.y), Point(b.x - o.x, b.y - o.y));
    }

public:
    Line(double x1 = 0, double y1 = 0, double x2 = 0, double y2 = 0)
        : start(x1, y1), end(x2, y2) {
    }

    string getType() const override { return "線分"; }
    const Point& getStart() const { return start; }
    const Point& getEnd() const { return end; }

    void display() const override {
        cout << "線分: (" << start.x << "," << start.y << ") - ("
            << end.x << "," << end.y << ")" << endl;
    }

    void save(ofstream& ofs) const override {
        ofs << "Line " << start.x << " " << start.y << " "
            << end.x << " " << end.y << endl;
    }

    bool intersects(const Shape& other) const override {
        return other.intersectsLine(*this);
    }

    bool intersectsPoint(const PointShape& p) const override {
        double c1 = cross(start, end, p.getPos());
        return (fabs(c1) < 1e-9) && onSegment(p.getPos());
    }

    bool intersectsLine(const Line& l) const override {
        double c1 = cross(start, end, l.start);
        double c2 = cross(start, end, l.end);
        double c3 = cross(l.start, l.end, start);
        double c4 = cross(l.start, l.end, end);

        if (fabs(c1) < 1e-9 && onSegment(l.start)) return true;
        if (fabs(c2) < 1e-9 && onSegment(l.end)) return true;
        if (fabs(c3) < 1e-9 && l.onSegment(start)) return true;
        if (fabs(c4) < 1e-9 && l.onSegment(end)) return true;

        return (c1 * c2 < 0) && (c3 * c4 < 0);
    }

    bool intersectsRect(const Rect& r) const override;
    bool intersectsCircle(const Circle& c) const override;
};

// ---------- 長方形クラス ----------
class Rect : public Shape {
private:
    double x, y, w, h; // 左上座標 + 幅・高さ
public:
    Rect(double x = 0, double y = 0, double w = 0, double h = 0)
        : x(x), y(y), w(w), h(h) {
    }

    string getType() const override { return "長方形"; }
    double left() const { return x; }
    double right() const { return x + w; }
    double top() const { return y; }
    double bottom() const { return y + h; }

    void display() const override {
        cout << "長方形: 左上(" << x << "," << y << ") 幅=" << w << " 高さ=" << h << endl;
    }

    void save(ofstream& ofs) const override {
        ofs << "Rect " << x << " " << y << " " << w << " " << h << endl;
    }

    bool intersects(const Shape& other) const override {
        return other.intersectsRect(*this);
    }

    bool intersectsPoint(const PointShape& p) const override {
        const Point& pt = p.getPos();
        return pt.x >= x && pt.x <= x + w && pt.y >= y && pt.y <= y + h;
    }

    bool intersectsLine(const Line& l) const override {
        // 線分の端点が長方形の内部 → 当たる
        Point s = l.getStart(), e = l.getEnd();
        if ((s.x >= x && s.x <= x + w && s.y >= y && s.y <= y + h) ||
            (e.x >= x && e.x <= x + w && e.y >= y && e.y <= y + h)) return true;

        // 各辺との交差判定
        vector<Line> edges = {
            Line(x, y, x + w, y),        // 上辺
            Line(x + w, y, x + w, y + h), // 右辺
            Line(x, y + h, x + w, y + h), // 下辺
            Line(x, y, x, y + h)          // 左辺
        };
        for (const auto& edge : edges) {
            if (l.intersectsLine(edge)) return true;
        }
        return false;
    }

    bool intersectsRect(const Rect& r) const override {
        return !(x + w <= r.x || r.x + r.w <= x || y + h <= r.y || r.y + r.h <= y);
    }

    bool intersectsCircle(const Circle& c) const override;
};

// ---------- 円クラス ----------
class Circle : public Shape {
private:
    Point center;
    double r;
public:
    Circle(double x = 0, double y = 0, double r = 0) : center(x, y), r(r) {}
    string getType() const override { return "円"; }
    const Point& getCenter() const { return center; }
    double getRadius() const { return r; }

    void display() const override {
        cout << "円: 中心(" << center.x << "," << center.y << ") 半径=" << r << endl;
    }

    void save(ofstream& ofs) const override {
        ofs << "Circle " << center.x << " " << center.y << " " << r << endl;
    }

    bool intersects(const Shape& other) const override {
        return other.intersectsCircle(*this);
    }

    bool intersectsPoint(const PointShape& p) const override {
        double dx = p.getPos().x - center.x;
        double dy = p.getPos().y - center.y;
        return dx * dx + dy * dy <= r * r + 1e-9;
    }

    bool intersectsLine(const Line& l) const override {
        Point A = l.getStart(), B = l.getEnd();
        double dx = B.x - A.x, dy = B.y - A.y;
        double t = max(0.0, min(1.0,
            ((center.x - A.x) * dx + (center.y - A.y) * dy) / (dx * dx + dy * dy)
        ));
        double cx = A.x + t * dx - center.x;
        double cy = A.y + t * dy - center.y;
        return cx * cx + cy * cy <= r * r + 1e-9;
    }

    bool intersectsRect(const Rect& r) const override {
        double cx = max(r.left(), min(center.x, r.right()));
        double cy = max(r.top(), min(center.y, r.bottom()));
        double dx = cx - center.x;
        double dy = cy - center.y;
        return dx * dx + dy * dy <= this->r * this->r + 1e-9;
    }

    bool intersectsCircle(const Circle& c) const override {
        double dx = center.x - c.center.x;
        double dy = center.y - c.center.y;
        double d = sqrt(dx * dx + dy * dy);
        return d <= r + c.r && d >= fabs(r - c.r);
    }
};

// 循環参照を解消するためのメソッド実装
bool PointShape::intersectsLine(const Line& l) const { return l.intersectsPoint(*this); }
bool PointShape::intersectsRect(const Rect& r) const { return r.intersectsPoint(*this); }
bool PointShape::intersectsCircle(const Circle& c) const { return c.intersectsPoint(*this); }
bool Line::intersectsRect(const Rect& r) const { return r.intersectsLine(*this); }
bool Line::intersectsCircle(const Circle& c) const { return c.intersectsLine(*this); }
bool Rect::intersectsCircle(const Circle& c) const { return c.intersectsRect(*this); }

// ---------- 図形管理クラス ----------
class ShapeManager {
private:
    vector<unique_ptr<Shape>> shapes;
    const string filename = "shapes_data.txt";

    void clearInput()const {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }

public:
    // 図形追加
    void addPoint() {
        double x, y;
        cout << "座標 x y → "; cin >> x >> y;
        shapes.push_back(make_unique<PointShape>(x, y));
        cout << "✅ 点を追加しました\n";
    }

    void addLine() {
        double x1, y1, x2, y2;
        cout << "始点x y 終点x y → "; cin >> x1 >> y1 >> x2 >> y2;
        shapes.push_back(make_unique<Line>(x1, y1, x2, y2));
        cout << "✅ 線分を追加しました\n";
    }

    void addRect() {
        double x, y, w, h;
        cout << "左上x y 幅 高さ → "; cin >> x >> y >> w >> h;
        shapes.push_back(make_unique<Rect>(x, y, w, h));
        cout << "✅ 長方形を追加しました\n";
    }

    void addCircle() {
        double x, y, r;
        cout << "中心x y 半径 → "; cin >> x >> y >> r;
        shapes.push_back(make_unique<Circle>(x, y, r));
        cout << "✅ 円を追加しました\n";
    }

    // 一覧表示
    void listShapes() const {
        if (shapes.empty()) { cout << "📋 図形が登録されていません\n"; return; }
        cout << "\n===== 登録図形一覧 (" << shapes.size() << "件) =====\n";
        for (size_t i = 0; i < shapes.size(); i++) {
            cout << "[" << i << "] "; shapes[i]->display();
        }
    }

    // 当たり判定（個別）
    void checkCollision() const {
        if (shapes.size() < 2) { cout << "⚠️ 図形が2つ以上必要です\n"; return; }
        int a, b;
        cout << "判定する図形番号を入力（例: 0 1）→ ";
        if (!(cin >> a >> b) || a < 0 || b < 0 || a >= (int)shapes.size() || b >= (int)shapes.size()) {
            cout << "❌ 無効な番号です\n"; clearInput(); return;
        }
        bool hit = shapes[a]->intersects(*shapes[b]);
        cout << "【結果】「" << shapes[a]->getType() << "」×「"
            << shapes[b]->getType() << "」→ "
            << (hit ? "✅ 当たっています" : "❌ 当たっていません") << "\n";
    }

    // 一括判定
    void checkAllCollisions() const {
        int count = 0;
        cout << "\n===== 一括当たり判定結果 =====\n";
        for (size_t i = 0; i < shapes.size(); i++) {
            for (size_t j = i + 1; j < shapes.size(); j++) {
                if (shapes[i]->intersects(*shapes[j])) {
                    cout << "[" << i << "] " << shapes[i]->getType()
                        << " ↔ [" << j << "] " << shapes[j]->getType()
                        << " ✅ 衝突\n";
                    count++;
                }
            }
        }
        if (count == 0) cout << "衝突する組み合わせはありません\n";
        else cout << "\n合計 " << count << " 組が衝突しています\n";
    }

    // ファイル保存
    void saveToFile() const {
        ofstream ofs(filename);
        if (!ofs) { cout << "❌ ファイル保存に失敗\n"; return; }
        for (const auto& s : shapes) s->save(ofs);
        cout << "💾 " << filename << " に保存しました（" << shapes.size() << "件）\n";
    }

    // ファイル読み込み
    void loadFromFile() {
        ifstream ifs(filename);
        if (!ifs) { cout << "❌ ファイルが見つかりません\n"; return; }
        shapes.clear();
        string type;
        while (ifs >> type) {
            if (type == "Point") {
                double x, y; ifs >> x >> y;
                shapes.push_back(make_unique<PointShape>(x, y));
            }
            else if (type == "Line") {
                double x1, y1, x2, y2; ifs >> x1 >> y1 >> x2 >> y2;
                shapes.push_back(make_unique<Line>(x1, y1, x2, y2));
            }
            else if (type == "Rect") {
                double x, y, w, h; ifs >> x >> y >> w >> h;
                shapes.push_back(make_unique<Rect>(x, y, w, h));
            }
            else if (type == "Circle") {
                double x, y, r; ifs >> x >> y >> r;
                shapes.push_back(make_unique<Circle>(x, y, r));
            }
        }
        cout << "📂 " << filename << " から読み込みました（" << shapes.size() << "件）\n";
    }
};

// ---------- メインメニュー ----------
void showMenu() {
    cout << "\n===== 図形当たり判定システム =====\n"
        << "1. 点を追加\n"
        << "2. 線分を追加\n"
        << "3. 長方形を追加\n"
        << "4. 円を追加\n"
        << "5. 登録図形を一覧表示\n"
        << "6. 2つの図形の当たり判定\n"
        << "7. 全ての組み合わせを一括判定\n"
        << "8. ファイルに保存\n"
        << "9. ファイルから読み込み\n"
        << "0. 終了\n"
        << "選択してください → ";
}

int main() {
    ShapeManager manager;
    int cmd;

    while (true) {
        showMenu();
        if (!(cin >> cmd)) {
            cout << "❌ 入力が無効です\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }
        cout << "----------------------------------------\n";

        switch (cmd) {
        case 1: manager.addPoint(); break;
        case 2: manager.addLine(); break;
        case 3: manager.addRect(); break;
        case 4: manager.addCircle(); break;
        case 5: manager.listShapes(); break;
        case 6: manager.checkCollision(); break;
        case 7: manager.checkAllCollisions(); break;
        case 8: manager.saveToFile(); break;
        case 9: manager.loadFromFile(); break;
        case 0: cout << "👋 終了します\n"; return 0;
        default: cout << "❌ 正しい番号を入力してください\n";
        }
    }
}
