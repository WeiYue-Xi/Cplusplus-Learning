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

### 2.3 常见陷阱

- **遗漏虚析构函数**：基类析构函数非 `virtual` 时，`delete basePtr` 不会调用派生类析构函数（未定义行为）。多态基类应使用 `public virtual` 析构函数（或 `protected` 非虚析构以禁止外部通过基类指针删除）。
- **对象切片（Object Slicing）**：按值传递或赋值（如 `Shape s = circle;`）会截断派生类成员并丢失动态类型，应始终用指针、智能指针或引用传递。
- **构造/析构期调用虚函数**：不会触发派生类重写版本，而是调用当前正在构造或析构层级自身的实现。
- **默认参数静态绑定**：虚函数实现按动态类型决定，但默认参数值在编译期按指针/引用的静态类型决定，避免在派生类中修改默认参数。
- **重写 vs 隐藏**：基类函数非 `virtual`，或派生类同名函数参数列表不同时，发生**隐藏**而非重写（可用 `using Base::func;` 引入基类重载）。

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
