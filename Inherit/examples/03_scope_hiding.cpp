#include "examples.h"

#include <iostream>
#include <string>

namespace {

// 1. 成员变量同名隐藏示例
class Person {
protected:
    std::string _name = "小李子";
    int _num = 111; // 身份证号
};

class Student : public Person {
public:
    void print() const {
        std::cout << "姓名: " << _name << '\n';
        std::cout << "默认访问 _num (Student::_num 学号): " << _num << '\n';
        std::cout << "显式访问 Person::_num (身份证号): " << Person::_num << '\n';
    }

protected:
    int _num = 999; // 与基类同名，构成隐藏
};

// 2. 成员函数隐藏 vs using 引入重载
class FuncBase {
public:
    void func() const { std::cout << "FuncBase::func()\n"; }
    void func(int x) const { std::cout << "FuncBase::func(int): " << x << '\n'; }
};

class HiddenDerived : public FuncBase {
public:
    // 只要函数名相同就构成隐藏，参数不同也不构成重载
    void func(double d) const { std::cout << "HiddenDerived::func(double): " << d << '\n'; }
};

class OverloadDerived : public FuncBase {
public:
    using FuncBase::func; // 将基类 func 的所有重载引入当前作用域
    void func(double d) const { std::cout << "OverloadDerived::func(double): " << d << '\n'; }
};

} // namespace

void demo_scope_hiding() {
    Student s;
    s.print();

    std::cout << "-- 函数隐藏与 using 重载引入 --\n";
    HiddenDerived hd;
    // hd.func();        // 编译错误：FuncBase::func() 被隐藏
    hd.FuncBase::func(); // 显式指定基类作用域访问
    hd.func(1);          // 调用 HiddenDerived::func(double)（int 隐式转 double）

    OverloadDerived od;
    od.func();           // 调用 FuncBase::func()
    od.func(5);          // 调用 FuncBase::func(int)
    od.func(3.14);       // 调用 OverloadDerived::func(double)
}
