#include "examples.h"

#include <iostream>
#include <memory>
#include <numbers>
#include <vector>

namespace {

class Shape {
public:
    virtual ~Shape() {
        std::cout << "  ~Shape()\n";
    }

    virtual double area() const = 0;

    virtual void draw() const {
        std::cout << "  Drawing generic shape\n";
    }
};

class Circle final : public Shape {
public:
    explicit Circle(double r) : radius_(r) {}

    ~Circle() override {
        std::cout << "  ~Circle()\n";
    }

    double area() const override {
        return std::numbers::pi * radius_ * radius_;
    }

    void draw() const override {
        std::cout << "  [Dynamic] Circle(r=" << radius_
                  << "), area = " << area() << '\n';
    }

private:
    double radius_;
};

class Rectangle : public Shape {
public:
    Rectangle(double w, double h) : width_(w), height_(h) {}

    ~Rectangle() override {
        std::cout << "  ~Rectangle()\n";
    }

    double area() const override {
        return width_ * height_;
    }

    void draw() const override {
        std::cout << "  [Dynamic] Rectangle(" << width_ << "x" << height_
                  << "), area = " << area() << '\n';
    }

private:
    double width_;
    double height_;
};

void draw_by_ref(const Shape& shape) {
    shape.draw();
}

} // namespace

void demo_dynamic_polymorphism() {
    std::cout << "\n=== 2. 动态多态与虚析构 ===\n";

    std::vector<std::unique_ptr<Shape>> shapes;
    shapes.push_back(std::make_unique<Circle>(2.0));
    shapes.push_back(std::make_unique<Rectangle>(3.0, 4.0));

    for (const auto& s : shapes) {
        draw_by_ref(*s);
    }

    std::cout << "  [释放智能指针容器，观察虚析构顺序]\n";
    shapes.clear();
}
