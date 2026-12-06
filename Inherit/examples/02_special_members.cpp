#include "examples.h"

#include <iostream>

namespace {

class MemberTag {
public:
    explicit MemberTag(int id) : id_(id) {
        std::cout << "  [构造] MemberTag(" << id_ << ")\n";
    }
    ~MemberTag() {
        std::cout << "  [析构] MemberTag(" << id_ << ")\n";
    }
private:
    int id_;
};

class Base {
public:
    explicit Base(int x) : x_(x) {
        std::cout << "  [构造] Base(" << x_ << ")\n";
    }

    Base(const Base& rhs) : x_(rhs.x_) {
        std::cout << "  [拷贝构造] Base(" << x_ << ")\n";
    }

    Base& operator=(const Base& rhs) {
        if (this != &rhs) {
            x_ = rhs.x_;
            std::cout << "  [赋值] Base::operator=(" << x_ << ")\n";
        }
        return *this;
    }

    virtual ~Base() {
        std::cout << "  [析构] Base(" << x_ << ")\n";
    }

    int x() const { return x_; }

protected:
    int x_;
};

class Derived : public Base {
public:
    // 1. 构造函数：显式初始化基类与成员对象
    Derived(int x, int y) : Base(x), tag_(y), y_(y) {
        std::cout << "  [构造] Derived(y=" << y_ << ")\n";
    }

    // 2. 拷贝构造函数：显式调用 Base(rhs)（传入派生类对象绑定到基类引用）
    Derived(const Derived& rhs) : Base(rhs), tag_(rhs.y_), y_(rhs.y_) {
        std::cout << "  [拷贝构造] Derived(y=" << y_ << ")\n";
    }

    // 3. 赋值运算符：必须加 Base::，否则同名隐藏导致递归调用自身
    Derived& operator=(const Derived& rhs) {
        if (this != &rhs) {
            Base::operator=(rhs);
            y_ = rhs.y_;
            std::cout << "  [赋值] Derived::operator=(y=" << y_ << ")\n";
        }
        return *this;
    }

    // 4. 析构函数：执行完毕后编译器自动调用 ~Base()
    ~Derived() override {
        std::cout << "  [析构] Derived(y=" << y_ << ")\n";
    }

    int y() const { return y_; }

private:
    MemberTag tag_;
    int y_;
};

class InheritedCtorDerived : public Base {
public:
    using Base::Base; // C++11 继承构造函数
    int extra = 99;
};

} // namespace

void demo_special_members() {
    std::cout << "-- 构造/拷贝/赋值/析构顺序 --\n";
    {
        Derived d1(10, 20);
        Derived d2 = d1;
        Derived d3(1, 2);
        d3 = d1;
        std::cout << "  d3 = (" << d3.x() << ", " << d3.y() << ")\n";
    }

    std::cout << "-- 继承构造函数 (using Base::Base) --\n";
    {
        InheritedCtorDerived d(42);
        std::cout << "  InheritedCtorDerived: x=" << d.x() << ", extra=" << d.extra << '\n';
    }

    std::cout << "-- 虚析构函数保证基类指针完整释放 --\n";
    Base* poly = new Derived(7, 8);
    delete poly;
}
