#include "examples.h"

#include <iostream>

namespace {

class Person {
public:
    Person() { ++_count; }
    inline static int _count = 0; // C++17 类内初始化，整个继承体系共享
};

class Student : public Person {};
class Teacher : public Person {};

class HiddenStaticStudent : public Person {
public:
    // 若派生类定义同名静态成员，同样会构成隐藏
    inline static int _count = 100;
};

} // namespace

void demo_static_members() {
    Person p;
    Student s1, s2;
    Teacher t;
    (void)p;
    (void)s1;
    (void)s2;
    (void)t;

    const int* addrPerson = &Person::_count;
    const int* addrStudent = &Student::_count;
    const int* addrTeacher = &Teacher::_count;
    std::cout << "Person::_count  = " << Person::_count << " (" << addrPerson << ")\n";
    std::cout << "Student::_count = " << Student::_count << " (" << addrStudent << ")\n";
    std::cout << "Teacher::_count = " << Teacher::_count << " (" << addrTeacher << ")\n";
    std::cout << "地址是否完全相同: "
              << (addrPerson == addrStudent && addrStudent == addrTeacher ? "是" : "否")
              << '\n';

    HiddenStaticStudent hs;
    (void)hs;
    std::cout << "HiddenStaticStudent::_count (隐藏后) = " << HiddenStaticStudent::_count
              << ", Person::_count (基类实际总计数) = " << Person::_count << '\n';
}
