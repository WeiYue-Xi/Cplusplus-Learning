#include "examples.h"

#include <iostream>
#include <string>
#include <variant>
#include <vector>

namespace {

// 1.1 函数重载
void print_value(int x) {
    std::cout << "  [Overload] int: " << x << '\n';
}

void print_value(const std::string& s) {
    std::cout << "  [Overload] string: " << s << '\n';
}

// 1.2 模板 + C++20 Concepts
template <typename T>
concept Drawable = requires(const T& obj) {
    obj.draw();
};

struct StaticCircle {
    void draw() const { std::cout << "  [Concept] StaticCircle::draw()\n"; }
};

struct StaticSquare {
    void draw() const { std::cout << "  [Concept] StaticSquare::draw()\n"; }
};

void render_static(const Drawable auto& shape) {
    shape.draw();
}

// 1.3 CRTP（奇异递归模板模式）
template <typename Derived>
class LoggerCRTP {
public:
    void log(const std::string& msg) const {
        static_cast<const Derived*>(this)->log_impl(msg);
    }
};

class ConsoleLogger : public LoggerCRTP<ConsoleLogger> {
public:
    void log_impl(const std::string& msg) const {
        std::cout << "  [CRTP ConsoleLogger] " << msg << '\n';
    }
};

class PrefixLogger : public LoggerCRTP<PrefixLogger> {
public:
    void log_impl(const std::string& msg) const {
        std::cout << "  [CRTP PrefixLogger] INFO: " << msg << '\n';
    }
};

// 1.4 std::variant + std::visit（无继承多态）
struct VariantDog {
    void speak() const { std::cout << "  [Variant] Dog: Woof!\n"; }
};

struct VariantCat {
    void speak() const { std::cout << "  [Variant] Cat: Meow!\n"; }
};

} // namespace

void demo_static_polymorphism() {
    std::cout << "=== 1. 静态多态 ===\n";

    print_value(42);
    print_value(std::string("C++20"));

    render_static(StaticCircle{});
    render_static(StaticSquare{});

    ConsoleLogger console_logger;
    PrefixLogger prefix_logger;
    console_logger.log("hello");
    prefix_logger.log("world");

    using VariantAnimal = std::variant<VariantDog, VariantCat>;
    std::vector<VariantAnimal> zoo = { VariantDog{}, VariantCat{} };
    for (const auto& animal : zoo) {
        std::visit([](const auto& a) { a.speak(); }, animal);
    }
}
