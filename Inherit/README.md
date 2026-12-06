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

## 2. 派生类的默认成员函数与构造析构

### 2.1 构造与析构顺序

创建派生类对象时的**构造顺序**：
1. 虚基类构造函数（若有虚继承，按继承图从左到右深度优先遍历顺序，每个虚基类只初始化一次）
2. 直接非虚基类构造函数（按继承列表声明顺序）
3. 派生类非静态数据成员的构造函数（按类中声明顺序，与初始化列表顺序无关）
4. 派生类自身的构造函数体

销毁对象时的**析构顺序**与构造顺序**完全相反**：派生类析构函数体 → 派生类成员析构 → 直接非虚基类析构 → 虚基类析构（即：先初始化基类再初始化派生类；先清理派生类再清理基类）。

### 2.2 派生类的 4 个常见默认成员函数

如果不显式编写，编译器默认生成的成员函数会自动调用基类对应版本来处理基类部分；若自己显式实现，必须遵循以下规则：

1. **构造函数**：必须调用基类构造函数初始化基类成员。如果基类没有默认构造函数，必须在派生类初始化列表中显式调用。
2. **拷贝构造函数**：必须调用基类的拷贝构造函数完成基类部分的拷贝初始化（将派生类对象 `rhs` 传给 `Base(rhs)`，利用了派生类可绑定到基类引用的特性）。
3. **赋值运算符重载（`operator=`）**：必须调用基类的 `operator=` 完成基类部分的复制。**注意派生类的 `operator=` 会隐藏基类的 `operator=`**，因此显式调用时必须指定基类作用域（`Base::operator=(rhs);`），否则会递归调用自身导致栈溢出。
4. **析构函数**：
   - 派生类析构函数执行完后，编译器会**自动**调用基类析构函数清理基类成员，以保证先析构派生类再析构基类的顺序（不要在函数体内手动调用 `Base::~Base()`，否则会导致重复析构）。
   - **析构函数名隐藏**：为支持多态场景下的析构重写（重写要求函数名相同），编译器会对析构函数名进行特殊处理，统一处理成 `destructor()`。因此在基类析构函数**不加 `virtual`** 的情况下，派生类析构函数与基类析构函数构成**隐藏**关系。

```cpp
class Base {
public:
    explicit Base(int x) : x_(x) {}
    Base(const Base& rhs) : x_(rhs.x_) {}
    Base& operator=(const Base& rhs) {
        if (this != &rhs) {
            x_ = rhs.x_;
        }
        return *this;
    }
    virtual ~Base() = default;
protected:
    int x_;
};

class Derived : public Base {
public:
    // 1. 构造函数：基类无默认构造时必须在初始化列表显式调用
    Derived(int x, int y) : Base(x), y_(y) {}

    // 2. 拷贝构造函数：显式调用 Base 的拷贝构造（传入 rhs 自动绑定基类部分）
    Derived(const Derived& rhs) : Base(rhs), y_(rhs.y_) {}

    // 3. 赋值运算符：必须加 Base:: 指定作用域，否则隐藏导致无限递归
    Derived& operator=(const Derived& rhs) {
        if (this != &rhs) {
            Base::operator=(rhs);
            y_ = rhs.y_;
        }
        return *this;
    }

    // 4. 析构函数：执行完毕后编译器自动调用 ~Base()，无需手动调用
    ~Derived() override = default;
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

## 3. 继承中的作用域与同名隐藏（Name Hiding）

### 3.1 隐藏规则

1. **独立作用域**：在继承体系中，**基类和派生类都有独立的作用域**。
2. **同名隐藏**：派生类和基类中有同名成员（变量或函数）时，派生类成员将屏蔽对基类同名成员的直接访问，这种情况称为**隐藏**（在派生类成员函数中或通过对象，可以使用 `基类::基类成员` 显式访问）。
3. **函数隐藏的判定**：如果是成员函数的隐藏，**只需要函数名相同就构成隐藏**（无论参数列表或返回值是否相同，都不构成重载）。
4. **工程建议**：在实际开发中，继承体系内**最好不要定义同名成员**，虽然语法上能编译运行，但非常容易造成混淆。

### 3.2 示例与显式访问

```cpp
// 成员变量隐藏示例
class Person {
protected:
    std::string _name = "小李子";
    int _num = 111; // 身份证号
};

class Student : public Person {
public:
    void print() {
        std::cout << "学号: " << _num << '\n';          // 访问 Student::_num (999)
        std::cout << "身份证号: " << Person::_num << '\n'; // 显式访问被隐藏的 Person::_num (111)
    }
protected:
    int _num = 999; // 学号，与 Person::_num 构成隐藏关系
};
```

若基类存在多个同名成员函数重载，在派生类中可以通过 `using` 声明将基类重载引入当前作用域，避免被隐藏：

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

-  基类成员函数前加 `virtual` 成为**虚函数**。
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

## 6. 继承与友元

- **友元关系不能继承**：基类的友元**不是**派生类的友元。
  - 基类的友元可以访问基类的 `private` / `protected` 成员（包括派生类对象中继承自基类的部分），但**不能访问派生类新增的 `private` / `protected` 成员**。
  - 若需要让该函数或类同时访问派生类的私有/保护成员，必须在派生类中**再次显式声明 `friend`**。
- **派生类的友元也不是基类的友元**：派生类的友元无法访问基类的 `private` 成员，也不能通过基类对象访问基类的 `protected` 成员（但可通过派生类对象访问基类 `protected` 成员）。

```cpp
class Student; // 前置声明，供 Person 中的友元函数参数使用

class Person {
public:
    friend void display(const Person& p, const Student& s);
protected:
    std::string _name = "张三";
};

class Student : public Person {
    // 若不在这里再次声明友元，display 无法访问 _stuNum
    friend void display(const Person& p, const Student& s);
protected:
    int _stuNum = 1001;
};

void display(const Person& p, const Student& s) {
    std::cout << p._name << '\n';   // OK：display 是 Person 的友元
    std::cout << s._stuNum << '\n'; // OK：display 也是 Student 的友元；若 Student 未声明则编译报错
}
```

---

## 7. 继承与静态成员

- **全继承体系共享同一份实例**：基类定义了 `static` 静态成员（静态成员变量或静态成员函数），则**整个继承体系中只有一个该成员的实例**。无论派生出多少个子类、创建多少个基类和派生类对象，都共享这同一个静态成员（内存地址完全相同）。
- **访问控制与隐藏**：
  - 静态成员同样遵循基类的访问限定符和派生类的继承方式（例如基类的 `private` 静态成员在派生类中不可直接访问）。
  - 如果派生类定义了同名的静态成员，也会构成**同名隐藏**，此时需要通过 `基类::静态成员` 显式访问基类的静态成员。
- **典型用法**：在基类构造函数中累加静态计数器，统计整个继承体系中创建（或当前存活）的对象总数（C++17 起可用 `inline static` 直接在类内定义并初始化）。

```cpp
class Person {
public:
    Person() { ++_count; }
    inline static int _count = 0; // C++17 类内初始化，整个继承体系共享这一份
};

class Student : public Person {};
class Teacher : public Person {};

int main() {
    Person p;
    Student s1, s2;
    Teacher t;

    // 基类与所有派生类共享同一个 _count，地址完全相同
    std::cout << Person::_count << '\n';  // 输出 4
    std::cout << Student::_count << '\n'; // 输出 4
    // &Person::_count == &Student::_count == &Teacher::_count
}
```

---

## 8. 多继承与菱形继承

### 8.1 继承模型（单继承、多继承、菱形继承）

- **单继承**：一个派生类**只有一个直接基类**时，称为单继承。
- **多继承**：一个派生类**有两个或以上直接基类**时，称为多继承（每个基类前需单独写明继承方式，否则 `class` 默认 `private` 继承、`struct` 默认 `public` 继承）。
- **多继承的内存模型与指针偏移**：
  - 多继承对象在内存中的布局顺序是：**先继承的基类在前面，后继承的基类在后面，派生类自己的成员放到最后面**。
  - 构造顺序严格按照继承列表声明顺序依次构造各基类，再构造成员变量，最后执行派生类构造函数体（析构顺序完全相反）。
  - 将派生类地址赋给不同基类指针时，编译器会自动进行指针偏移（`Base1*` 指向对象起始位置，`Base2*` 向后偏移跳过 `Base1` 子对象）。

```text
Derived : public Base1, public Base2 内存模型：
[ Base1 子对象 ] [ Base2 子对象 ] [ Derived 成员 ]
^                ^
Base1* p1        Base2* p2 (向后偏移)
```

### 8.2 多继承的成员同名二义性

当多个直接基类中存在同名成员时（即使函数参数列表不同，跨基类也不会自动构成重载），直接访问会引发编译期二义性：

```cpp
class Base1 { public: void foo(int) {} };
class Base2 { public: void foo(double) {} };
class Derived : public Base1, public Base2 {};

Derived d;
// d.foo(1);        // 编译错误：对 foo 的调用有二义性
d.Base1::foo(1);    // OK：显式指定基类作用域（或用 using 引入重载）
```

### 8.3 菱形继承与虚继承（`virtual`）

**菱形继承**是多继承的一种特殊情况：两个基类继承自同一个公共基类，而派生类又同时继承这两个基类：

```text
      Person (_name)
      /            \
  Student        Teacher
      \            /
        Assistant
```

- **菱形继承的问题**：从对象成员模型可以看出，普通继承下 `Assistant` 对象中会存在**两份 `Person` 成员**，从而导致**数据冗余**和**访问二义性**（`a._name` 编译报错，即使写成 `a.Student::_name` 也只能解决二义性，无法解决两份数据冗余）。
- **语言与工程实践**：支持多继承就不可避免会出现菱形继承（如 Java 直接不支持多继承来规避该问题）。因此**在工程实践中通常不建议设计出菱形继承模型**（更推荐“单一实体基类 + 多个纯虚接口类”的组合方式）。
- **解决方案（虚继承 `virtual`）**：在中间层 `Student`、`Teacher` 继承 `Person` 时加上 `virtual`，使 `Person` 成为**虚基类**：

```cpp
class Person {
public:
    Person(std::string name) : _name(std::move(name)) {}
    std::string _name;
};

class Student : virtual public Person {
public:
    Student(std::string name, int stuId) : Person(std::move(name)), _stuId(stuId) {}
    int _stuId;
};

class Teacher : virtual public Person {
public:
    Teacher(std::string name, int workId) : Person(std::move(name)), _workId(workId) {}
    int _workId;
};

class Assistant : public Student, public Teacher {
public:
    // 虚基类 Person 必须由最终派生类 Assistant 负责直接初始化；
    // 构造 Assistant 时，Student 和 Teacher 初始化列表中的 Person(...) 会被忽略。
    Assistant(std::string name, int stuId, int workId)
        : Person(std::move(name)), Student("", stuId), Teacher("", workId) {}
};
```

> **虚继承要点**：
> 1. `Assistant` 中只保留**一份共享的 `Person` 子对象**，`a._name` 不再有二义性和冗余。
> 2. 虚基类总是**最先构造**，且由最派生类（`Assistant`）直接初始化。
> 3. 共享虚基类子对象在派生类中的偏移需通过虚基表指针间接定位，因此**不能**用 `static_cast` 从虚基类向下转型到派生类，必须使用 `dynamic_cast`。

---

## 9. 继承 vs 组合（设计原则）

- **优先使用组合（Composition）而非继承**：
  - 继承体现 **is-a**（是一个）的强耦合关系；基类实现改动容易影响派生类。
  - 组合体现 **has-a**（有一个）的弱耦合关系；通过成员变量持有其他类或接口，更易维护与测试。
- **何时使用 `public` 继承**：需要满足**里氏替换原则（LSP）**，或需要抽象基类定义接口并实现运行时多态时。
- **替代 `private` 继承**：绝大多数情况下用组合更清晰。
- **防止多态基类拷贝切片**：多态基类通常应禁止公开的拷贝与移动赋值，需要复制完整多态对象时可提供虚函数 `clone()`。
