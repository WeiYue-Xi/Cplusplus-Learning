#include "examples/examples.h"

#include <iostream>

int main() {
    std::cout << "=== 1. 基本语法与继承方式 ===\n";
    demo_inheritance_access();

    std::cout << "\n=== 2. 派生类的默认成员函数与构造析构 ===\n";
    demo_special_members();

    std::cout << "\n=== 3. 继承中的作用域与同名隐藏 ===\n";
    demo_scope_hiding();

    std::cout << "\n=== 4. 虚函数、重写与多态 ===\n";
    demo_polymorphism();

    std::cout << "\n=== 5. 基类和派生类间的转换与对象切片 ===\n";
    demo_conversion_slicing();

    std::cout << "\n=== 6. 继承与友元 ===\n";
    demo_friend_inheritance();

    std::cout << "\n=== 7. 继承与静态成员 ===\n";
    demo_static_members();

    std::cout << "\n=== 8. 多继承与菱形继承 ===\n";
    demo_multiple_diamond();

    std::cout << "\n=== 9. 继承 vs 组合 ===\n";
    demo_composition_vs_inheritance();

    return 0;
}
