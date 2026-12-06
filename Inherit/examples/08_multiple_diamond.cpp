#include "examples.h"

#include <iostream>
#include <string>

namespace {

// 1. 多继承内存布局与同名二义性
class Base1 {
public:
    void foo(int x) const { std::cout << "Base1::foo(" << x << ")\n"; }
    int a = 1;
};

class Base2 {
public:
    void foo(double x) const { std::cout << "Base2::foo(" << x << ")\n"; }
    int b = 2;
};

class MultiDerived : public Base1, public Base2 {
public:
    int c = 3;
};

// 2. 普通菱形继承（存在两份基类数据冗余与二义性）
class PlainPerson {
public:
    std::string _name = "普通基类";
};
class PlainStudent : public PlainPerson { public: int _stuId = 1; };
class PlainTeacher : public PlainPerson { public: int _workId = 2; };
class PlainAssistant : public PlainStudent, public PlainTeacher {};

// 3. 虚继承解决菱形继承问题
class Person {
public:
    explicit Person(std::string name) : _name(std::move(name)) {
        std::cout << "  [构造] 虚基类 Person: " << _name << '\n';
    }
    virtual ~Person() = default;
    std::string _name;
};

class Student : virtual public Person {
public:
    Student(std::string name, int stuId) : Person(std::move(name)), _stuId(stuId) {
        std::cout << "  [构造] Student: stuId=" << _stuId << '\n';
    }
    int _stuId;
};

class Teacher : virtual public Person {
public:
    Teacher(std::string name, int workId) : Person(std::move(name)), _workId(workId) {
        std::cout << "  [构造] Teacher: workId=" << _workId << '\n';
    }
    int _workId;
};

class Assistant : public Student, public Teacher {
public:
    // 虚基类 Person 必须由最终派生类 Assistant 直接初始化
    Assistant(std::string name, int stuId, int workId)
        : Person(std::move(name)), Student("ignored", stuId), Teacher("ignored", workId) {
        std::cout << "  [构造] Assistant\n";
    }
};

} // namespace

void demo_multiple_diamond() {
    std::cout << "-- 1. 多继承指针偏移与同名二义性 --\n";
    MultiDerived md;
    Base1* p1 = &md;
    Base2* p2 = &md;
    std::cout << "Base1* 原始地址: " << static_cast<const void*>(p1) << '\n';
    std::cout << "Base2* 原始地址: " << static_cast<const void*>(p2) << " (向后偏移)\n";
    std::cout << "C++ 指针比较 (p2 == &md): " << (p2 == &md ? "true" : "false") << '\n';
    // md.foo(1); // 编译错误：跨基类不构成重载，存在二义性
    md.Base1::foo(10);
    md.Base2::foo(3.14);

    std::cout << "-- 2. 普通菱形继承（两份 Person 子对象） --\n";
    PlainAssistant pa;
    pa.PlainStudent::_name = "学生视角";
    pa.PlainTeacher::_name = "教师视角";
    std::cout << "PlainStudent::_name=" << pa.PlainStudent::_name
              << ", PlainTeacher::_name=" << pa.PlainTeacher::_name << '\n';
    std::cout << "两份 _name 地址相同? "
              << (&pa.PlainStudent::_name == &pa.PlainTeacher::_name ? "是" : "否") << '\n';

    std::cout << "-- 3. 虚继承解决菱形继承 --\n";
    Assistant va("小王", 202601, 9001);
    const std::string* sNameAddr = &va.Student::_name;
    const std::string* tNameAddr = &va.Teacher::_name;
    std::cout << "Assistant::_name=" << va._name
              << ", Student视角地址=" << static_cast<const void*>(sNameAddr)
              << ", Teacher视角地址=" << static_cast<const void*>(tNameAddr)
              << ", 地址相同? " << (sNameAddr == tNameAddr ? "是" : "否") << '\n';

    // 虚基类向下转型必须使用 dynamic_cast，不能使用 static_cast
    Person* basePtr = &va;
    if (auto* asstPtr = dynamic_cast<Assistant*>(basePtr)) {
        std::cout << "dynamic_cast 从虚基类还原 Assistant 成功: stuId=" << asstPtr->_stuId
                  << ", workId=" << asstPtr->_workId << '\n';
    }
}
