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

### 2.3 纯虚函数与抽象类

1. **纯虚函数（`= 0`）**：
   - 在虚函数声明末尾写 `= 0` 即为纯虚函数，用于规定派生类必须实现的接口契约。
   - **纯虚函数可以有函数体**（需在**类外**定义）：即便提供了实现，所在类依然是抽象类，派生类仍必须重写它，可在派生类内部通过 `Base::func()` 显式复用这段公共实现。

2. **抽象类规则**：
   - **判定**：包含至少一个纯虚函数（包括继承而来但未重写的纯虚函数）的类即抽象类。
   - **不可直接实例化**：不能定义抽象类对象，也不能作为按值传参或按值返回的类型，但可以声明**基类指针或引用**实现接口与实现分离。
   - **部分重写仍为抽象类**：派生类只有重写基类的**全部**纯虚函数后才能实例化；若只重写部分纯虚函数，派生类自身依然是抽象类。
   - **纯虚析构函数特例**：可将析构函数设为 `virtual ~Base() = 0;` 让类成为抽象类，但**必须在类外提供析构函数体**（如 `Base::~Base() {}`），因为派生类析构结束时一定会链式调用基类析构函数，否则会产生链接错误。

3. **抽象类 vs 接口类（工程习惯）**：
   - C++ 语法没有 `interface` 关键字。工程上通常把**既有纯虚函数、又有成员变量/构造函数/公共实现**的类称为抽象类；把**无成员变量、仅含虚析构函数与纯虚函数**的抽象类称为**接口类**（如 `IDrawable`）。

```cpp
class AbstractBase {
public:
    virtual ~AbstractBase() = 0;      // 纯虚析构函数
    virtual void work() const = 0;    // 纯虚函数
};

// 纯虚析构函数必须在类外给出定义；普通纯虚函数也可以在类外给出默认实现
inline AbstractBase::~AbstractBase() = default;
inline void AbstractBase::work() const { std::cout << "AbstractBase default work\n"; }

class Concrete : public AbstractBase {
public:
    void work() const override {
        AbstractBase::work(); // 显式复用纯虚函数的基类默认实现
    }
};
```

### 2.4 虚函数的重写（覆盖）规则

在 C++ 中，**重写**与**覆盖**均指 **Override**：派生类重新实现基类的虚函数，从而在运行期用派生类版本覆盖基类虚表中的函数入口。

1. **成立条件**：
   - 基类函数声明为 `virtual`；
   - **三同**：函数名相同、参数列表相同、`const` / 引用限定符一致；
   - **返回值相同**（两个特例除外）：
     - **协变（Covariance，了解即可）**：基类虚函数返回某个类的指针或引用（如 `Base*` / `Base&`），派生类可返回其**公有派生类**的指针或引用（如 `Derived*` / `Derived&`）；
     - **析构函数重写**：基类析构为 `virtual` 时，虽然 `~Base()` 与 `~Derived()` 名称不同，编译器仍视作重写。

> **关于协变的补充（了解）**：
> - 返回的指针/引用不限于当前继承链自身，也可以是另一组存在 `public` 继承关系的类（如基类返回 `A*`，派生类返回 `B*`，其中 `B : public A`）。
> - **限制**：只支持原生指针或引用（按值返回对象及 `std::unique_ptr` 等智能指针均不支持协变）；`const` 修饰不能丢失；只能“基类→派生类”同向变窄，不能逆变。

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
```

2. **派生类重写时不加 `virtual` 的情况**：
   - **基类有 `virtual`，派生类不加 `virtual`**：**依然构成重写**，并且该函数的虚函数属性会继续向下传递（多层继承中的后续子类仍然可以重写它）。
   - **未写 `override` 时的风险**：如果基类有 `virtual`，派生类既不写 `virtual` 也不写 `override`，签名完全一致时仍能多态；但一旦参数类型或 `const` 写错，编译器不会报错，而是静默退化为“隐藏”。
   - **基类本身无 `virtual`**：派生类不加 `virtual` 时，只是一般的同名**隐藏**，不会发生动态绑定。
   - **工程规范**：基类声明 `virtual`，派生类**省略 `virtual` 并显式加上 `override`（或 `final`）**，既简洁又能让编译器校验签名。

```cpp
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

| 对比维度 | 重载（Overload） | 重写 / 覆盖（Override） | 隐藏 / 重定义（Hide） |
| :--- | :--- | :--- | :--- |
| **所在作用域** | **同一作用域**（同一个类或同一命名空间） | **基类与派生类**（不同作用域） | **基类与派生类**（不同作用域） |
| **函数名** | 必须相同 | 必须相同 | 必须相同 |
| **参数列表** | **必须不同**（个数/类型/顺序，或成员函数 `const` 不同） | **必须完全相同**（含末尾 `const`/引用限定符） | **任意**（参数不同必隐藏；参数相同但基类非 `virtual` 也隐藏） |
| **返回值** | 可同可不同（**仅返回值不同不能重载**） | 必须相同（协变、虚析构除外） | 可同可不同 |
| **`virtual` 要求** | 不要求 | **基类必须为 `virtual`** | 不要求（基类有 `virtual` 但参数不同时也是隐藏） |
| **绑定时机** | 编译期（静态绑定） | 运行期（动态绑定） | 编译期（按调用者静态类型决定） |

### 2.5 常见陷阱

- **遗漏虚析构函数**：基类析构函数非 `virtual` 时，`delete basePtr` 不会调用派生类析构函数（未定义行为）。多态基类应使用 `public virtual` 析构函数（或 `protected` 非虚析构以禁止外部通过基类指针删除）。
- **对象切片（Object Slicing）**：按值传递或赋值（如 `Shape s = circle;`）会截断派生类成员并丢失动态类型，应始终用指针、智能指针或引用传递。
- **构造/析构期调用虚函数**：不会触发派生类重写版本，而是调用当前正在构造或析构层级自身的实现。
- **默认参数静态绑定**：虚函数实现按动态类型决定，但默认参数值在编译期按指针/引用的静态类型决定，避免在派生类中修改默认参数。
- **访问权限静态检查**：访问权限在编译期按指针/引用的静态类型检查，运行期仍会通过虚表调用派生类的实际重写函数（即使派生类将其放在 `private` 下，但建议保持一致）。
- **隐藏屏蔽基类重载**：若派生类定义了与基类同名但参数不同的函数，会隐藏基类所有同名版本；可在派生类中使用 `using Base::func;` 重新引入。

---

## 3. 底层原理（vptr 与 vtable）

主流编译器通过 **虚表指针（vptr）+ 虚函数表（vtable）** 实现动态多态：

1. **虚函数表（vtable）的归属与构成**：
   - **同类型共用，不同类型独立**：同类型的对象共用同一张虚表；基类与派生类各自拥有独立的虚表。
   - **本质与末尾标记**：本质是一个存放虚函数指针的数组。MSVC（VS）通常会在表尾放一个 `0x00000000` 作为结束标记，而 GCC（g++）不放（C++ 标准未作规定）。
   - **派生类虚表的 3 个部分**：
     1. 继承自基类、未重写的虚函数地址；
     2. 派生类重写后**覆盖**对应槽位的新虚函数地址；
     3. 派生类自己新增的虚函数地址。
2. **虚表指针（vptr）的独立性**：
   - 每个多态对象实例内隐含一个指向所属类 `vtable` 的 `vptr`（构造时初始化）。
   - 单继承下，派生类复用基类子对象的 `vptr`，一般不会再额外生成第二个；但派生类对象中的 `vptr` 与独立基类对象的 `vptr` 是相互独立的（就像成员各自独立一样），分别指向各自类型的虚表。
3. **各部分的存储位置**：
   - **虚函数指令**：与普通函数一样，编译后存放在**代码段（`.text`）**，只是把函数入口地址填入了虚表；
   - **虚函数表（vtable）**：通常存放在**只读数据段（常量区 / `.rodata`）**；
   - **虚表指针（vptr）**：随对象本身存放在对象所在内存（栈、堆或全局/静态区）。
4. **调用过程与开销**：
   - **过程**：`basePtr->draw()` 运行时通过 `basePtr` 取 `vptr` → 查 `vtable` 对应偏移槽位 → 跳转调用目标函数。
   - **开销**：每个对象增加一个指针大小（`sizeof(void*)`），每次调用多一次间接寻址，且通常难以内联。

---

## 4. 静态绑定与动态绑定

**绑定（Binding）**是指将函数调用与具体的函数体地址关联起来的过程，核心取决于**静态类型**（声明时的类型，编译期确定）与**动态类型**（内存中实际指向对象的类型，运行期确定）。

1. **静态绑定（早绑定）**：在**编译期**按指针/引用的**静态类型**确定调用目标，无虚表寻址开销。
   - **触发场景**：普通非虚函数、重载/模板/CRTP、通过值对象调用（`obj.f()`）、作用域限定调用（`p->Base::f()`）、构造/析构期间调用虚函数，以及**虚函数的默认参数与访问权限检查**。
2. **动态绑定（晚绑定）**：在**运行期**按实际对象的**动态类型**，经 `vptr -> vtable` 决定调用目标。
   - **触发场景**：基类声明了 `virtual` 且被派生类重写，同时通过**基类指针或基类引用**调用（且未使用 `Base::` 显式限定）。

下面以 GCC（x86-64，`-O0`，Intel 汇编格式）在 `call_demo(const Base* p)` 中分别调用 `p->normal()`（非虚函数）、`p->vfunc()`（虚函数）和 `p->Base::vfunc()`（作用域限定）生成的实际汇编为例，直观对比两者的底层指令差异：

```asm
; 1. p->normal() —— 静态绑定：编译期直接写死 Base::normal() 的地址
mov  rax, QWORD PTR 16[rbp]   ; 取出基类指针 p
mov  rcx, rax                 ; 传入 this 指针（Windows x64 第 1 参数寄存器）
call _ZNK4Base6normalEv       ; 直接调用固定符号 Base::normal() const

; 2. p->vfunc() —— 动态绑定：运行期经 vptr -> vtable 间接寻址
mov  rax, QWORD PTR 16[rbp]   ; 取出指针 p（指向实际对象，首地址存放 vptr）
mov  rax, QWORD PTR [rax]     ; 解引用对象首地址，拿到虚表指针 vptr
add  rax, 16                  ; 偏移 +16 字节（跳过虚析构函数占用的 2 个槽位）
mov  rdx, QWORD PTR [rax]     ; 从 vtable 中取出目标函数地址存入 rdx
mov  rax, QWORD PTR 16[rbp]   ; 再次取出 p 作为 this
mov  rcx, rax                 ; 传入 this 指针
call rdx                      ; 运行期间接调用寄存器 rdx 中的实际函数地址

; 3. p->Base::vfunc() —— 作用域限定：跳过虚表，强制静态绑定
mov  rax, QWORD PTR 16[rbp]   ; 取出指针 p
mov  rcx, rax                 ; 传入 this 指针
call _ZNK4Base5vfuncEv        ; 直接调用 Base::vfunc() const
```

> **虚表内存布局对应关系（`_ZTV7Derived`）**：
> - `vptr + 0`：`Derived::~Derived()`（完整对象析构 `D1`）
> - `vptr + 8`：`Derived::~Derived()`（删除析构 `D0`）
> - `vptr + 16`：`Derived::vfunc() const`（`_ZNK7Derived5vfuncEv`）
>
> 当 `p` 实际指向 `Derived` 对象时，`vptr` 指向 `_ZTV7Derived`，因此 `call rdx` 会跳入 `Derived::vfunc()`；当 `p` 指向 `Base` 对象时，`vptr` 指向 `_ZTV4Base`，`call rdx` 则跳入 `Base::vfunc()`。这就是静态绑定（`call 固定地址`）与动态绑定（`call 寄存器间接地址`）在指令层面的本质区别。

| 对比维度 | 静态绑定（早绑定） | 动态绑定（晚绑定） |
| :--- | :--- | :--- |
| **确定时机** | 编译期 | 运行期 |
| **依据类型** | 指针/引用的**静态类型** | 实际对象的**动态类型** |
| **底层机制** | 直接生成目标函数调用（可内联） | 经 `vptr -> vtable` 间接寻址 |
| **典型场景** | 非虚函数、重载、模板、默认参数、`Base::f()` | 通过基类指针/引用调用的虚函数 |

---

## 5. 静态多态 vs 动态多态

| 维度 | 静态多态 | 动态多态 |
| :--- | :--- | :--- |
| **绑定时机** | 编译期 | 运行期 |
| **性能** | 无虚表跳转，易内联 | 需经 `vptr -> vtable` 间接调用 |
| **空间开销** | 无额外 `vptr`（多类型实例化可能增大代码体积） | 每个对象多一个 `vptr` |
| **扩展性** | 要求类型编译期可见 | 支持运行期扩展与异构容器统一管理 |
| **适用场景** | 性能敏感路径、泛型算法库、封闭类型集 | 接口解耦、插件系统、UI/状态/策略模式 |
