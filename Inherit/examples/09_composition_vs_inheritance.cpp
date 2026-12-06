#include "examples.h"

#include <iostream>
#include <memory>
#include <string>

namespace {

// 1. 组合 (has-a)：将引擎作为 Car 的成员接口，松耦合且易于替换
class Engine {
public:
    virtual ~Engine() = default;
    virtual std::string type() const = 0;
};

class ElectricEngine final : public Engine {
public:
    std::string type() const override { return "纯电驱动"; }
};

class FuelEngine final : public Engine {
public:
    std::string type() const override { return "燃油驱动"; }
};

class Car {
public:
    Car(std::string model, std::unique_ptr<Engine> engine)
        : model_(std::move(model)), engine_(std::move(engine)) {}

    void drive() const {
        std::cout << model_ << " 使用 [" << engine_->type() << "] 行驶中。\n";
    }

private:
    std::string model_;
    std::unique_ptr<Engine> engine_;
};

// 2. 多态基类防切片：禁止公开拷贝赋值，通过虚函数 clone() 完整复制多态对象
class Prototype {
public:
    virtual ~Prototype() = default;
    Prototype(const Prototype&) = delete;
    Prototype& operator=(const Prototype&) = delete;

    virtual std::unique_ptr<Prototype> clone() const = 0;
    virtual void show() const = 0;

protected:
    Prototype() = default;
};

class ConcreteItem final : public Prototype {
public:
    explicit ConcreteItem(std::string tag) : tag_(std::move(tag)) {}

    std::unique_ptr<Prototype> clone() const override {
        return std::make_unique<ConcreteItem>(tag_ + "_copy");
    }

    void show() const override {
        std::cout << "ConcreteItem: " << tag_ << '\n';
    }

private:
    std::string tag_;
};

} // namespace

void demo_composition_vs_inheritance() {
    Car ev("Model E", std::make_unique<ElectricEngine>());
    Car gas("Model G", std::make_unique<FuelEngine>());
    ev.drive();
    gas.drive();

    std::unique_ptr<Prototype> item = std::make_unique<ConcreteItem>("配置A");
    std::unique_ptr<Prototype> copied = item->clone();
    item->show();
    copied->show();
}
