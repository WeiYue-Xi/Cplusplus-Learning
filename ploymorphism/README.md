# C++ 多态（Polymorphism）

**多态**指用统一的接口操作不同类型对象时，不同类型表现出各自的行为。按函数绑定时机分为两类：

- **静态多态（编译期 / 早绑定）**：编译期确定调用目标，无运行期寻址开销。
- **动态多态（运行期 / 晚绑定）**：运行期根据对象实际类型决定调用目标。

---

## 1. 静态多态（编译期多态）

### 1.1 函数重载与运算符重载

同一作用域内函数名相同、参数列表不同，编译器按实参类型匹配：

```cpp
void print(int x) { std::cout << "int: " << x << '\n'; }
void print(const std::string& s) { std::cout << "string: " << s << '\n'; }
```

### 1.2 模板与 C++20 Concepts

编译期为不同类型生成对应代码，配合 `concept` 约束接口：

```cpp
template <typename T>
concept Drawable = requires(const T& obj) {
    obj.draw();
};

struct Circle {
    void draw() const { std::cout << "Draw Circle\n"; }
};

struct Square {
    void draw() const { std::cout << "Draw Square\n"; }
};

void render(const Drawable auto& shape) {
    shape.draw();
}
```

### 1.3 CRTP（奇异递归模板模式）

派生类将自身作为模板参数传给基类，在基类中通过静态转换调用派生类实现：

```cpp
template <typename Derived>
class Base {
public:
    void interface() const {
        static_cast<const Derived*>(this)->implementation();
    }
};

class ImplA : public Base<ImplA> {
public:
    void implementation() const { std::cout << "ImplA\n"; }
};
```

### 1.4 `std::variant` + `std::visit`

类型集合在编译期固定时，无需继承体系即可统一存放在容器中分派：

```cpp
struct Dog { void speak() const { std::cout << "Woof!\n"; } };
struct Cat { void speak() const { std::cout << "Meow!\n"; } };

using Animal = std::variant<Dog, Cat>;

std::vector<Animal> zoo = { Dog{}, Cat{} };
for (const auto& a : zoo) {
    std::visit([](const auto& animal) { animal.speak(); }, a);
}
```

---

## 2. 动态多态（运行期多态）

### 2.1 三个必要条件

1. 存在 `public` 继承关系；
2. 派生类重写（`override`）基类的 `virtual` 虚函数（函数名、参数列表、`const`/引用限定符一致）；
3. 通过**基类指针或基类引用**调用该虚函数。

### 2.2 核心关键字

| 关键字 / 语法 | 作用 |
| :--- | :--- |
| `virtual` | 在基类中声明虚函数，开启动态绑定 |
| `override` | 显式标记重写，编译器校验签名是否与基类虚函数匹配 |
| `final` | 修饰虚函数时禁止子类继续重写；修饰类时禁止被继承 |
| `= 0` | 纯虚函数；含纯虚函数的类为**抽象类**，不可实例化 |
| `virtual ~Base()` | **虚析构函数**，确保通过基类指针 `delete` 派生类对象时正确释放资源 |

```cpp
class Shape {
public:
    virtual ~Shape() = default;
    virtual double area() const = 0;
    virtual void draw() const { std::cout << "Drawing shape\n"; }
};

class Circle final : public Shape {
public:
    explicit Circle(double r) : radius_(r) {}
    double area() const override { return 3.1415926535 * radius_ * radius_; }
    void draw() const override { std::cout << "Circle: " << area() << '\n'; }

private:
    double radius_;
};

void render(const Shape& s) {
    s.draw(); // 运行期动态分派
}
```

### 2.3 虚函数的重写（覆盖）规则

在 C++ 中，**重写**与**覆盖**均指 **Override**：派生类重新实现基类的虚函数，从而在运行期用派生类版本覆盖基类虚表中的函数入口。

1. **成立条件**：
   - 基类函数声明为 `virtual`；
   - **三同**：函数名相同、参数列表相同、`const` / 引用限定符一致；
   - **返回值相同**（两个特例除外）：
     - **协变（Covariance）**：基类虚函数返回基类指针或引用（`Base*` / `Base&`），派生类可返回对应的派生类指针或引用（`Derived*` / `Derived&`）；
     - **析构函数重写**：基类析构为 `virtual` 时，虽然 `~Base()` 与 `~Derived()` 名称不同，编译器仍视作重写。

2. **派生类重写时不加 `virtual` 的情况**：
   - **基类有 `virtual`，派生类不加 `virtual`**：**依然构成重写**，并且该函数的虚函数属性会继续向下传递（多层继承中的后续子类仍然可以重写它）。
   - **未写 `override` 时的风险**：如果基类有 `virtual`，派生类既不写 `virtual` 也不写 `override`，签名完全一致时仍能多态；但一旦参数类型或 `const` 写错，编译器不会报错，而是静默退化为“隐藏”。
   - **基类本身无 `virtual`**：派生类不加 `virtual` 时，只是一般的同名**隐藏**，不会发生动态绑定。
   - **工程规范**：基类声明 `virtual`，派生类**省略 `virtual` 并显式加上 `override`（或 `final`）**，既简洁又能让编译器校验签名。

```cpp
class Document {
public:
    virtual ~Document() = default;
    virtual Document* clone() const { return new Document(*this); }
};

class PdfDocument : public Document {
public:
    PdfDocument* clone() const override { return new PdfDocument(*this); } // 协变返回
};

// 派生类不写 virtual 也不写 override，仍保留虚函数特性并可被继续重写
class BaseLayer {
public:
    virtual ~BaseLayer() = default;
    virtual void run() const { std::cout << "BaseLayer\n"; }
};

class MidLayer : public BaseLayer {
public:
    void run() const { std::cout << "MidLayer\n"; } // 未写 virtual，但依然是虚函数
};

class TopLayer : public MidLayer {
public:
    void run() const override { std::cout << "TopLayer\n"; } // 仍可覆盖
};
```

3. **基类有 `private` 成员 / 虚函数的情况**：
   - **基类的 `private` 虚函数依然可以被派生类重写（NVI 模式）**：访问控制是在**编译期**检查的，虚函数覆盖是在**运行期**通过虚表分派的。派生类虽然不能在函数体内直接调用基类的 `private` 虚函数（`Base::step()` 不可访问），但可以重写它；当基类通过 `public` 非虚接口（NVI，Non-Virtual Interface）调用该 `private virtual` 函数时，运行期会动态分派到派生类的重写版本。
   - **基类 `public` 虚函数被派生类重写到 `private`**：通过基类指针/引用调用时，编译器按基类的 `public` 权限检查通过，运行期仍会调用派生类的 `private` 实现；但直接通过派生类对象调用会报访问权限错误。
   - **基类的 `private` 非虚函数**：派生类既无法访问，也不构成重写；若派生类定义了同名函数，只是相互独立的普通成员函数（构成隐藏）。

```cpp
// NVI（Non-Virtual Interface）模式：基类提供 public 非虚接口 + private 虚钩子
class TaskBase {
public:
    virtual ~TaskBase() = default;
    void execute() const {
        std::cout << "[Before]\n";
        step(); // 运行期动态分派到派生类重写的 private 虚函数
        std::cout << "[After]\n";
    }

private:
    virtual void step() const { std::cout << "TaskBase::step\n"; }
};

class CustomTask : public TaskBase {
private:
    void step() const override { std::cout << "CustomTask::step\n"; }
};
```

4. **重载 vs 重写（覆盖） vs 隐藏（重定义）**：

| 概念 | 作用域 | 是否要求 `virtual` | 判定条件 |
| :--- | :--- | :--- | :--- |
| **重载（Overload）** | 同一作用域 | 否 | 函数名相同，参数列表不同 |
| **重写 / 覆盖（Override）** | 基类与派生类 | **是** | 函数名、参数列表、限定符一致，返回值相同或协变 |
| **隐藏 / 重定义（Hide）** | 基类与派生类 | 否（或参数不同） | 函数名相同但不满足重写条件，会屏蔽基类所有同名函数 |

### 2.4 常见陷阱

- **遗漏虚析构函数**：基类析构函数非 `virtual` 时，`delete basePtr` 不会调用派生类析构函数（未定义行为）。多态基类应使用 `public virtual` 析构函数（或 `protected` 非虚析构以禁止外部通过基类指针删除）。
- **对象切片（Object Slicing）**：按值传递或赋值（如 `Shape s = circle;`）会截断派生类成员并丢失动态类型，应始终用指针、智能指针或引用传递。
- **构造/析构期调用虚函数**：不会触发派生类重写版本，而是调用当前正在构造或析构层级自身的实现。
- **默认参数静态绑定**：虚函数实现按动态类型决定，但默认参数值在编译期按指针/引用的静态类型决定，避免在派生类中修改默认参数。
- **访问权限静态检查**：访问权限在编译期按指针/引用的静态类型检查，运行期仍会通过虚表调用派生类的实际重写函数（即使派生类将其放在 `private` 下，但建议保持一致）。
- **隐藏屏蔽基类重载**：若派生类定义了与基类同名但参数不同的函数，会隐藏基类所有同名版本；可在派生类中使用 `using Base::func;` 重新引入。

---

## 3. 底层原理（vptr 与 vtable）

主流编译器通过 **虚表指针（vptr）+ 虚函数表（vtable）** 实现动态多态：

- **vtable**：每个含虚函数的类在编译期生成一张只读函数指针表，按声明顺序保存虚函数地址；派生类重写某虚函数时，对应槽位替换为派生类函数地址。
- **vptr**：每个多态对象实例内隐含一个指向所属类 `vtable` 的指针（在对象构造时初始化）。
- **调用过程**：`basePtr->draw()` 运行时通过 `basePtr` 取 `vptr` → 查 `vtable` 对应偏移槽位 → 跳转调用目标函数。
- **开销**：每个对象增加一个指针大小（`sizeof(void*)`），每次调用多一次间接寻址，且通常难以内联。

---

## 4. 静态多态 vs 动态多态

| 维度 | 静态多态 | 动态多态 |
| :--- | :--- | :--- |
| **绑定时机** | 编译期 | 运行期 |
| **性能** | 无虚表跳转，易内联 | 需经 `vptr -> vtable` 间接调用 |
| **空间开销** | 无额外 `vptr`（多类型实例化可能增大代码体积） | 每个对象多一个 `vptr` |
| **扩展性** | 要求类型编译期可见 | 支持运行期扩展与异构容器统一管理 |
| **适用场景** | 性能敏感路径、泛型算法库、封闭类型集 | 接口解耦、插件系统、UI/状态/策略模式 |
