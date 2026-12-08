#include "examples.h"

#include <iostream>
#include <memory>
#include <numbers>
#include <type_traits>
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

// 纯虚函数（含类外定义）、纯虚析构函数与部分重写仍为抽象类示例
class AbstractPlugin {
public:
    virtual ~AbstractPlugin() = 0; // 纯虚析构：必须在类外提供定义
    virtual const char* name() const = 0;
    virtual void run() const = 0;  // 纯虚函数也可以在类外提供默认实现
};

AbstractPlugin::~AbstractPlugin() {
    std::cout << "  ~AbstractPlugin()\n";
}

void AbstractPlugin::run() const {
    std::cout << "  [AbstractPlugin::run] base default setup -> ";
}

class PartialPlugin : public AbstractPlugin {
public:
    // 只重写了 name()，未重写 run()，因此 PartialPlugin 依然是抽象类
    const char* name() const override { return "ConcretePlugin"; }
};

class ConcretePlugin final : public PartialPlugin {
public:
    ~ConcretePlugin() override {
        std::cout << "  ~ConcretePlugin()\n";
    }

    void run() const override {
        AbstractPlugin::run(); // 显式调用纯虚函数的基类默认实现
        std::cout << name() << " executing\n";
    }
};

static_assert(std::is_abstract_v<AbstractPlugin>, "AbstractPlugin must be abstract");
static_assert(std::is_abstract_v<PartialPlugin>, "PartialPlugin must remain abstract");
static_assert(!std::is_abstract_v<ConcretePlugin>, "ConcretePlugin must be instantiable");

void draw_by_ref(const Shape& shape) {
    shape.draw();
}

} // namespace

void demo_dynamic_polymorphism() {
    std::cout << "\n=== 2. 动态多态、纯虚函数与虚析构 ===\n";

    std::vector<std::unique_ptr<Shape>> shapes;
    shapes.push_back(std::make_unique<Circle>(2.0));
    shapes.push_back(std::make_unique<Rectangle>(3.0, 4.0));

    for (const auto& s : shapes) {
        draw_by_ref(*s);
    }

    std::cout << "  [释放智能指针容器，观察虚析构顺序]\n";
    shapes.clear();

    std::cout << "  [纯虚析构、类外纯虚函数体与部分重写抽象类示例]\n";
    std::unique_ptr<AbstractPlugin> plugin = std::make_unique<ConcretePlugin>();
    plugin->run();
    plugin.reset();
}
