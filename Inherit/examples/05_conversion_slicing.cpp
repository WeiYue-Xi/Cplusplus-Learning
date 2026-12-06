#include "examples.h"

#include <iostream>
#include <string>
#include <typeinfo>

namespace {

class Animal {
public:
    explicit Animal(std::string name) : name_(std::move(name)) {}
    virtual ~Animal() = default;

    virtual void speak() const {
        std::cout << name_ << ": Animal sound\n";
    }

    const std::string& getName() const { return name_; }

private:
    std::string name_;
};

class Dog : public Animal {
public:
    Dog(std::string name, std::string breed)
        : Animal(std::move(name)), breed_(std::move(breed)) {}

    void speak() const override {
        std::cout << getName() << " (" << breed_ << "): Woof!\n";
    }

    void fetch() const {
        std::cout << getName() << " 正在捡球。\n";
    }

private:
    std::string breed_;
};

} // namespace

void demo_conversion_slicing() {
    // 对比普通类型转换：int -> double 产生临时对象，必须加 const 引用
    int a = 1;
    const double& dRef = a;
    std::cout << "普通类型转换需 const 引用: dRef=" << dRef << '\n';

    Dog dog("来福", "边牧");

    // 1. 向上转型：public 继承例外，直接绑定到派生类中的基类部分，无需加 const
    Animal sliced = dog;    // 按值拷贝：发生对象切片，丢失 Dog 部分
    Animal& baseRef = dog;  // 基类引用：不切片，保留多态
    Animal* basePtr = &dog; // 基类指针：不切片，保留多态

    std::cout << "[按值切片] ";
    sliced.speak();
    std::cout << "[基类引用] ";
    baseRef.speak();

    // 2. 向下转型：static_cast（编译期，需调用者确保真实类型）
    Dog* d1 = static_cast<Dog*>(basePtr);
    std::cout << "[static_cast] ";
    d1->fetch();

    // 3. 向下转型：dynamic_cast（运行时 RTTI 安全检查）
    if (Dog* d2 = dynamic_cast<Dog*>(basePtr)) {
        std::cout << "[dynamic_cast 指针成功] ";
        d2->fetch();
    }

    Animal pureAnimal("无名动物");
    Animal* pAnimal = &pureAnimal;
    Dog* failedPtr = dynamic_cast<Dog*>(pAnimal);
    std::cout << "[dynamic_cast 指针失败] result=" << (failedPtr == nullptr ? "nullptr" : "非空") << '\n';

    try {
        Dog& failedRef = dynamic_cast<Dog&>(pureAnimal);
        failedRef.fetch();
    } catch (const std::bad_cast& e) {
        std::cout << "[dynamic_cast 引用失败] 捕获 std::bad_cast: " << e.what() << '\n';
    }
}
