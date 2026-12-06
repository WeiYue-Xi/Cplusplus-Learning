#include "examples.h"

#include <iostream>
#include <string>

namespace {

class Student; // 前置声明，供 Person 中的友元声明使用

class Person {
public:
    friend void baseFriendOnly(const Person& p, const Student& s);
    friend void displayBoth(const Person& p, const Student& s);

protected:
    std::string _name = "张三";
};

class Student : public Person {
    // 若不在 Student 中再次声明 friend，displayBoth 将无法访问 _stuNum
    friend void displayBoth(const Person& p, const Student& s);

protected:
    int _stuNum = 1001;
};

void baseFriendOnly(const Person& p, const Student& s) {
    std::cout << "[仅基类友元] 可访问 Person::_name=" << p._name << '\n';
    // 即使传入的是 Student，也只能作为 Person 访问基类部分；不能访问 s._stuNum
    const Person& sAsBase = s;
    std::cout << "[仅基类友元] 通过基类引用访问 Student 的基类部分 _name=" << sAsBase._name << '\n';
    // std::cout << s._stuNum; // 编译错误：友元关系不能继承
}

void displayBoth(const Person& p, const Student& s) {
    std::cout << "[双类均声明友元] Person::_name=" << p._name
              << ", Student::_stuNum=" << s._stuNum << '\n';
}

} // namespace

void demo_friend_inheritance() {
    Person p;
    Student s;
    baseFriendOnly(p, s);
    displayBoth(p, s);
}
