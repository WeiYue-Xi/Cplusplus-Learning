#include "examples.h"

#include <iostream>
#include <string>

namespace {

class AnimalBase {
public:
    AnimalBase() = default;
    AnimalBase(const AnimalBase&) = default;
    virtual ~AnimalBase() = default;

    virtual std::string sound() const { return "AnimalBase sound"; }
};

class Puppy : public AnimalBase {
public:
    std::string sound() const override { return "Puppy: Arf!"; }
};

void pass_by_value(AnimalBase animal) {
    // 按值传递发生对象切片，动态类型退化为 AnimalBase
    std::cout << "  [By Value (Slicing)] " << animal.sound() << '\n';
}

void pass_by_ref(const AnimalBase& animal) {
    std::cout << "  [By Const Ref] " << animal.sound() << '\n';
}

} // namespace

void demo_object_slicing() {
    std::cout << "\n=== 3. 对象切片陷阱 ===\n";
    Puppy puppy;
    pass_by_value(puppy);
    pass_by_ref(puppy);
}
