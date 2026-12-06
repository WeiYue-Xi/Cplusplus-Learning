#include "examples.h"

#include <iostream>
#include <memory>

namespace {

class Animal {
public:
    Animal() {
        // 构造期间动态类型是 Animal，调用虚函数不会派发到派生类
        std::cout << "[Animal 构造内调用 speak] ";
        speak();
    }

    virtual ~Animal() = default;

    virtual void speak() const {
        std::cout << "Animal sound\n";
    }
};

class Dog : public Animal {
public:
    void speak() const override {
        std::cout << "Dog: Woof!\n";
    }
};

// final 修饰类：禁止再被继承；final 修饰虚函数：禁止子类再重写
class Cat final : public Animal {
public:
    void speak() const override final {
        std::cout << "Cat: Meow!\n";
    }
};

// 抽象基类（含纯虚函数，不可直接实例化）
class Shape {
public:
    virtual ~Shape() = default;
    virtual double area() const = 0;
};

class Circle final : public Shape {
public:
    explicit Circle(double r) : r_(r) {}
    double area() const override { return 3.1415926 * r_ * r_; }
private:
    double r_;
};

class Rectangle final : public Shape {
public:
    Rectangle(double w, double h) : w_(w), h_(h) {}
    double area() const override { return w_ * h_; }
private:
    double w_;
    double h_;
};

void makeSound(const Animal& a) {
    a.speak();
}

} // namespace

void demo_polymorphism() {
    Dog dog;
    Cat cat;
    makeSound(dog);
    makeSound(cat);

    // Shape s; // 编译错误：抽象类不能直接实例化
    std::unique_ptr<Shape> s1 = std::make_unique<Circle>(2.0);
    std::unique_ptr<Shape> s2 = std::make_unique<Rectangle>(3.0, 4.0);
    std::cout << "Circle area = " << s1->area() << ", Rectangle area = " << s2->area() << '\n';
}
