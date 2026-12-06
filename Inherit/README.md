# C++ 继承（Inheritance）核心知识点整理

继承是面向对象编程（OOP）的三大核心特性（封装、继承、多态）之一。它允许在已有类（**基类 / 父类**）的基础上定义新类（**派生类 / 子类**），实现代码复用、接口统一与运行时多态。

---

## 1. 基本语法与继承方式

### 1.1 基本语法

```cpp
class Base {
public:
    int pub_val = 1;
protected:
    int prot_val = 2;
private:
    int priv_val = 3;
};

class Derived : public Base {
public:
    void accessTest() {
        pub_val = 10;   // OK：基类 public 成员在派生类中仍为 public
        prot_val = 20;  // OK：基类 protected 成员在派生类中仍为 protected
        // priv_val = 30; // 编译错误：基类 private 成员在派生类中不可直接访问
    }
};
```

- 如果不写继承方式：`class` 默认为 **`private` 继承**，`struct` 默认为 **`public` 继承**。
- 实际开发中绝大多数场景使用 **`public` 继承**，表示 **is-a**（是一个）关系。

### 1.2 三种继承方式对访问权限的影响

| 基类成员权限 | `public` 继承 | `protected` 继承 | `private` 继承 |
| :--- | :--- | :--- | :--- |
| `public` | `public` | `protected` | `private` |
| `protected` | `protected` | `protected` | `private` |
| `private` | 不可直接访问 | 不可直接访问 | 不可直接访问 |

> **注意**：基类的 `private` 成员实际上已被派生类对象包含，只是受访问控制限制，派生类无法直接访问，只能通过基类提供的 `public` 或 `protected` 接口间接操作。友元关系不能继承。

---

## 2. 派生类的构造与析构

### 2.1 构造与析构顺序

创建派生类对象时的**构造顺序**：
1. 虚基类构造函数（若有虚继承，按继承图从左到右深度优先遍历顺序，每个虚基类只初始化一次）
2. 直接非虚基类构造函数（按继承列表声明顺序）
3. 派生类非静态数据成员的构造函数（按类中声明顺序，与初始化列表顺序无关）
4. 派生类自身的构造函数体

销毁对象时的**析构顺序**与构造顺序**完全相反**：派生类析构函数体 → 派生类成员析构 → 直接非虚基类析构 → 虚基类析构。

### 2.2 显式调用基类构造函数

若基类没有默认构造函数（或需要传参初始化），派生类必须在**成员初始化列表**中显式调用基类构造函数：

```cpp
class Base {
public:
    explicit Base(int x) : x_(x) {}
    virtual ~Base() = default;
protected:
    int x_;
};

class Derived : public Base {
public:
    Derived(int x, int y) : Base(x), y_(y) {}
private:
    int y_;
};
```

### 2.3 继承构造函数（C++11）

如果派生类不需要新增构造逻辑，可以用 `using` 直接继承基类的构造函数：

```cpp
class Derived : public Base {
public:
    using Base::Base; // 继承 Base 的构造函数
};
```

`Derived d(42);` 会直接调用 `Base(int)` 初始化基类子对象；派生类新增成员按其默认初始化规则处理。

### 2.4 虚析构函数的重要性

通过基类指针对派生类对象执行 `delete` 时，基类析构函数**必须是 `virtual`**，否则只会调用基类析构函数，造成派生类资源泄漏（未定义行为）：

```cpp
class Base {
public:
    virtual ~Base() = default;
};
```

> **经验法则**：如果一个类打算被继承且可能通过基类指针多态删除，其析构函数应当为 `public virtual`；如果不希望通过基类指针删除派生类，则应设为 `protected` 非虚析构函数。

---

## 3. 作用域与同名隐藏（Name Hiding）

- **同名隐藏**：只要派生类定义了与基类同名的成员（变量或函数），无论函数参数列表或返回类型是否相同，基类的所有同名重载都会被**隐藏**（不是重载）。
- **解决方法**：
  1. 使用作用域运算符显式指定：`d.Base::func();`
  2. 在派生类中使用 `using` 声明将基类重载引入当前作用域：

```cpp
class Base {
public:
    void func() {}
    void func(int) {}
};

class Derived : public Base {
public:
    using Base::func;      // 引入 Base::func 的所有重载
    void func(double) {}   // 与 Base::func 构成重载，而非隐藏
};
```

---

## 4. 虚函数、重写与多态

### 4.1 重写（Override）与动态绑定

- 基类成员函数前加 `virtual` 成为**虚函数**。
- 通过**基类的指针或引用**调用虚函数时，程序会在运行时根据对象的**动态类型**决定调用哪个版本，这称为**动态绑定（运行时多态）**。

```cpp
#include <iostream>

class Animal {
public:
    virtual ~Animal() = default;
    virtual void speak() const {
        std::cout << "Animal sound\n";
    }
};

class Dog : public Animal {
public:
    void speak() const override {
        std::cout << "Woof!\n";
    }
};

void makeSound(const Animal& a) {
    a.speak(); // 传入 Dog 时输出 "Woof!"
}
```

### 4.2 `override` 与 `final`（C++11）

- **`override`**：显式声明该函数重写了基类的虚函数。若函数名、参数列表、`const`/引用限定符或返回类型与基类不匹配，编译器直接报错。
- **`final`**：
  - 用在类上：`class Dog final : public Animal {};` —— 禁止该类再被继承。
  - 用在虚函数上：`void speak() const override final;` —— 禁止派生类继续重写该虚函数。

### 4.3 纯虚函数与抽象类

```cpp
class Shape {
public:
    virtual ~Shape() = default;
    virtual double area() const = 0; // 纯虚函数
};
```

- 包含至少一个纯虚函数的类称为**抽象类**，**不能直接实例化**（但可以定义抽象类的指针或引用）。
- 派生类必须重写所有纯虚函数，否则依然是抽象类。若将析构函数声明为纯虚函数，仍须为它提供函数体定义。

### 4.4 虚函数底层机制简述（vtable 与 vptr）

- 含有虚函数的类通常会生成一张**虚函数表（vtable）**，存放各虚函数地址；每个对象实例内部含有一个**虚表指针（vptr）**，指向所属类的 `vtable`。
- **注意**：在**构造函数和析构函数期间**，对象的动态类型被视为当前正在构造/析构的类，此时调用虚函数**不会**动态派发到更下层的派生类版本。

---

## 5. 基类和派生类间的转换与对象切片

### 5.1 对象切片（切割）

在 **`public` 继承**前提下，将派生类对象**按值**赋给基类对象（或按值传参）时，实际上是通过**基类的拷贝构造函数**或**拷贝赋值运算符重载函数**完成的。该过程只拷贝基类子对象部分，派生类自定义的成员与多态行为会丢失，就像把派生类独有部分切掉一样，因此称为**切割 / 切片（Object Slicing）**：

```cpp
Dog dog;
Animal copy = dog;       // 发生切片！通过 Animal 拷贝构造完成，copy 的动态类型是 Animal
Animal& ref = dog;       // 不切片，直接绑定到 dog 中的 Animal 部分，保留多态
copy.speak();            // 输出 "Animal sound"
ref.speak();             // 输出 "Woof!"
```

**规避方式**：借用对象使用基类引用或指针；需要转移所有权时使用智能指针（如 `std::unique_ptr<Animal>`）。

### 5.2 继承体系中的转换规则

1. **派生类对象 → 基类的指针 / 引用（无需 `const` 的特殊例外）**
   - 普通类型转换时，中间会产生**临时对象**（具有常性），因此引用绑定必须加 `const`，如：`int a = 1; const double& d = a;`。
   - 在 **`public` 继承**中，这是一个**特殊处理的例外**：派生类对象可以直接赋值给基类的**指针**或**引用**（`Animal* p = &dog;`、`Animal& r = dog;`），**不需要加 `const`**。
   - 原因：指针和引用直接绑定到派生类对象内部的**基类部分**，不会产生临时对象。这也意味着一个基类的指针或引用，既可能指向基类对象，也可能指向派生类对象。
2. **派生类对象 → 基类对象**
   - 允许（`public` 继承下），通过基类的拷贝构造或赋值重载完成，产生**切片**。
3. **基类对象 → 派生类对象**
   - **不能**直接赋值（`Derived d = b;` 编译报错），除非派生类显式提供了接收 `Base` 的构造函数。
4. **基类的指针 / 引用 → 派生类的指针 / 引用（向下转型）**
   - 不能隐式转换，必须通过强制类型转换完成，且**只有当基类指针/引用实际指向派生类对象时才是安全的**。
   - `static_cast<Derived*>(base_ptr)`：编译期静态转换，无运行时类型检查；仅在明确知道对象真实类型时使用，若实际指向非 `Derived` 对象则行为未定义。**不能**用于跨越虚基类（`virtual` 继承）的向下转型。
   - `dynamic_cast<Derived*>(base_ptr)`：利用 **RTTI**（Run-Time Type Information，要求基类是多态类型，即至少含有一个虚函数）在运行时识别真实类型后进行安全转换，也支持虚继承与多重继承交叉转型。指针转换失败返回 `nullptr`，引用转换失败抛出 `std::bad_cast`（需包含 `<typeinfo>`）。

```cpp
Dog dog;
Animal animal;
Animal* pet = &dog;

// 1. 安全的运行时向下转型（指针）
if (Dog* dogPtr = dynamic_cast<Dog*>(pet)) {
    dogPtr->speak(); // 转换成功
}

pet = &animal;
Dog* failed = dynamic_cast<Dog*>(pet); // 实际是 Animal，返回 nullptr

// 2. 确定真实类型时的静态向下转型（无运行时检查）
Animal* realDog = &dog;
Dog* d2 = static_cast<Dog*>(realDog); // OK：确保 realDog 确实指向 Dog
```

| 转换方向 / 方式 | 是否安全 | 是否要求虚函数 | 适用场景 |
| :--- | :--- | :--- | :--- |
| 派生类 → 基类（指针/引用） | 安全（隐式） | 否 | 通用接口接收、实现多态 |
| 派生类 → 基类（按值赋值） | 发生切片 | 否 | 仅需基类部分状态时（多态场景应避免） |
| 基类 → 派生类（`static_cast`） | 需调用方保证 | 否 | 逻辑上已确定真实类型且非虚继承 |
| 基类 → 派生类（`dynamic_cast`） | 运行时检查 | **是** | 不确定真实类型时的安全向下转型 / 交叉转型 |

---

## 6. 多重继承与菱形继承

### 6.1 多重继承的二义性

```cpp
class A { public: void foo() {} };
class B { public: void foo() {} };
class C : public A, public B {};

C c;
// c.foo(); // 编译错误：对 foo 的调用有二义性
c.A::foo(); // OK：显式指定作用域
```

### 6.2 菱形继承与虚继承（`virtual`）

当两个基类继承自同一个公共基类，而派生类又同时继承这两个基类时，会形成**菱形继承**：

```text
     Base
    /    \
   A      B
    \    /
      C
```

- **问题**：普通继承下，`C` 中会包含**两份 `Base` 子对象**，造成数据冗余和访问二义性。
- **解决**：中间类 `A`、`B` 继承 `Base` 时使用**虚继承（`virtual`）**：

```cpp
class Base {
public:
    Base(int v) : val(v) {}
    int val;
};

class A : virtual public Base {
public:
    A(int v) : Base(v) {}
};

class B : virtual public Base {
public:
    B(int v) : Base(v) {}
};

class C : public A, public B {
public:
    // 虚基类 Base 由最终派生类 C 负责直接初始化，A 和 B 初始化列表中的 Base(v) 会被忽略
    C(int v) : Base(v), A(v), B(v) {}
};
```

---

## 7. 继承 vs 组合（设计原则）

- **优先使用组合（Composition）而非继承**：
  - 继承体现 **is-a**（是一个）的强耦合关系；基类实现改动容易影响派生类。
  - 组合体现 **has-a**（有一个）的弱耦合关系；通过成员变量持有其他类或接口，更易维护与测试。
- **何时使用 `public` 继承**：需要满足**里氏替换原则（LSP）**，或需要抽象基类定义接口并实现运行时多态时。
- **替代 `private` 继承**：绝大多数情况下用组合更清晰。
- **防止多态基类拷贝切片**：多态基类通常应禁止公开的拷贝与移动赋值，需要复制完整多态对象时可提供虚函数 `clone()`。
