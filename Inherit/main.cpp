#include <iostream>
#include <string>

// 1. 基类（父类）
class Animal {
public:
    Animal(std::string name, int age) : name_(std::move(name)), age_(age) {
        std::cout << "[构造] Animal: " << name_ << '\n';
    }

    // 基类析构函数建议加上 virtual，避免通过基类指针删除派生类时漏掉派生类析构
    virtual ~Animal() {
        std::cout << "[析构] Animal: " << name_ << '\n';
    }

    // 普通成员函数：所有子类可直接复用
    void eat() const {
        std::cout << name_ << " 正在吃东西。\n";
    }

    // 虚函数：允许派生类重写（实现多态）
    virtual void speak() const {
        std::cout << name_ << " 发出了声音。\n";
    }

    const std::string& getName() const { return name_; }

protected:
    // protected 成员：类外不可访问，但派生类内部可以访问
    int age_;

private:
    // private 成员：派生类内部也无法直接访问，只能通过基类接口（如 getName()）获取
    std::string name_;
};

// 2. 派生类（子类）：public 继承 Animal
class Dog : public Animal {
public:
    // 派生类必须在初始化列表中显式调用基类构造函数
    Dog(std::string name, int age, std::string breed)
        : Animal(std::move(name), age), breed_(std::move(breed)) {
        std::cout << "[构造] Dog: " << getName() << " (" << breed_ << ")\n";
    }

    ~Dog() override {
        std::cout << "[析构] Dog: " << getName() << '\n';
    }

    // 重写基类的虚函数（override 让编译器检查签名是否与基类一致）
    void speak() const override {
        std::cout << getName() << "（" << age_ << "岁，" << breed_ << "）：汪汪！\n";
    }

    // 派生类新增的成员函数
    void fetch() const {
        std::cout << getName() << " 正在捡球。\n";
    }

private:
    std::string breed_; // 派生类新增的成员变量
};

int main() {
    std::cout << "=== 1. 基本继承与构造/析构顺序 ===\n";
    {
        Dog dog("旺财", 3, "金毛");
        dog.eat();    // 继承自基类 Animal
        dog.speak();  // 调用 Dog 重写后的版本
        dog.fetch();  // Dog 自己的方法

        // dog.age_;  // 编译错误：protected 成员在类外不可访问
        // dog.name_; // 编译错误：private 成员在类外不可访问
    } // 离开作用域：先析构 Dog，再析构 Animal

    std::cout << "\n=== 2. 基类指针/引用与多态 ===\n";
    Animal* ptr = new Dog("小黑", 2, "拉布拉多");
    ptr->eat();
    ptr->speak(); // 动态绑定：实际调用 Dog::speak()
    delete ptr;   // 因为 ~Animal() 是 virtual，会先调用 ~Dog() 再调用 ~Animal()

    std::cout << "\n=== 3. 派生类与基类转换 ===\n";
    {
        Dog dog("来福", 4, "边牧");

        // 3.1 向上转型（派生类 -> 基类）：隐式安全转换
        Animal sliced = dog;       // 按值拷贝：发生对象切片，丢失 Dog 部分
        Animal& baseRef = dog;     // 基类引用：不切片，保留多态
        Animal* basePtr = &dog;    // 基类指针：不切片，保留多态

        std::cout << "按值拷贝（切片）: ";
        sliced.speak();            // 调用 Animal::speak()
        std::cout << "基类引用: ";
        baseRef.speak();           // 调用 Dog::speak()

        // Dog d2 = sliced;        // 编译错误：基类对象不能直接赋值给派生类对象

        // 3.2 向下转型（基类 -> 派生类）：必须显式转换
        // static_cast：编译期转换（需确保真实指向 Dog）
        Dog* d1 = static_cast<Dog*>(basePtr);
        d1->fetch();

        // dynamic_cast：运行时安全检查（基类需有虚函数）
        if (Dog* d2 = dynamic_cast<Dog*>(basePtr)) {
            std::cout << "dynamic_cast 成功: ";
            d2->fetch();
        }

        Animal pureAnimal("无名动物", 1);
        Animal* pAnimal = &pureAnimal;
        Dog* d3 = dynamic_cast<Dog*>(pAnimal); // 实际不是 Dog，返回 nullptr
        std::cout << "pureAnimal 转为 Dog* 结果: " << (d3 == nullptr ? "nullptr" : "成功") << '\n';
    }

    return 0;
}
