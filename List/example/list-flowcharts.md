# `XiYue::list` 头文件详细流程图

本文档基于 [list.h](list.h)（命名空间 `XiYue`）制作，覆盖头文件的类模板结构、函数调用总览、内存链表拓扑以及每个成员函数的详细执行流程。

> [!NOTE]
> 头文件依赖标准库 `<cstddef>`、`<initializer_list>`、`<iterator>`、`<memory>`，实现了一个**带头哨兵节点的双向循环链表**（`list<T>`），并通过单模板参数化生成 `iterator` 与 `const_iterator`。

---

## 1. 头文件整体架构与调用总览

### 1.1 类模板结构与关系

对应源码：[list_node](list.h#L14-L26) · [_list_iterator](list.h#L32-L109) · [list](list.h#L111-L293)

```mermaid
classDiagram
    class list_node~T~ {
        +T _data
        +list_node~T~* _next
        +list_node~T~* _prev
        +list_node(const T& x = T())
    }

    class _list_iterator~T, Ref, Ptr~ {
        +Node* _node
        +iterator_category : bidirectional_iterator_tag
        +value_type : T
        +difference_type : ptrdiff_t
        +pointer : Ptr
        +reference : Ref
        +_list_iterator(Node* node = nullptr)
        +operator*() Ref
        +operator->() Ptr
        +operator++() Self&
        +operator++(int) Self
        +operator--() Self&
        +operator--(int) Self
        +operator==(const Self&) bool
        +operator!=(const Self&) bool
    }

    class list~T~ {
        -Node* _head
        -size_t _size = 0
        +list()
        +list(initializer_list~T~)
        +list(const list&)
        +operator=(const list&) list&
        +~list()
        +begin() iterator / const_iterator
        +end() iterator / const_iterator
        +size() size_t
        +insert(iterator, const T&) iterator
        +erase(iterator) iterator
        +push_back(const T&) void
        +push_front(const T&) void
        +pop_back() void
        +pop_front() void
        +clear() void
    }

    list~T~ *-- list_node~T~ : "哨兵 _head 管理环形节点"
    _list_iterator~T, Ref, Ptr~ --> list_node~T~ : "_node 指向目标节点"
    list~T~ ..> _list_iterator~T, Ref, Ptr~ : "实例化 iterator 与 const_iterator"
```

### 1.2 成员函数调用依赖总图

所有高阶操作最终收敛到底层的 `insert`、`erase` 与哨兵节点管理，按**入口层 → 复用层 → 核心原语层 → 节点内存操作**四层展开（`begin()`、`end()` 及迭代器自增/自减作为定位方式标注在调用边上）：

```mermaid
flowchart TD
    subgraph Entry["1. 对外入口：构造、赋值与析构"]
        subgraph Ctor["构造阶段（均先执行 _head = new Node 并自环）"]
            direction LR
            C1["list()（仅建哨兵）"]
            C2["list(initializer_list)"]
            C3["list(const list#38;)"]
        end
        C4["operator=(const list#38;)"]
        D1["~list()"]
    end

    subgraph Mid["2. 复用层：两端操作与清空"]
        PB["push_back(x)"]
        PF["push_front(x)"]
        CLR["clear()"]
        PPB["pop_back()"]
        PPF["pop_front()"]
        SD["释放哨兵：delete _head"]
    end

    subgraph Core["3. 核心原语层（唯一维护结构与 _size）"]
        INS["insert(pos, x)"]
        ERS["erase(pos)"]
    end

    subgraph Prim["4. 底层节点与内存操作"]
        N_NEW["new Node(x) → 四步接线 → ++_size"]
        N_DEL["前后跨过 cur 重连 → delete cur → --_size"]
    end

    C2 -->|"遍历 il 逐个尾插"| PB
    C3 -->|"遍历 lt（begin/end/++it）"| PB
    C4 -->|"this != #38;lt 时逐个复制"| PB
    C4 -->|"this != #38;lt 先清空旧表"| CLR
    D1 -->|"1. 清空元素"| CLR
    D1 -->|"2. 销毁头节点"| SD

    PB -->|"pos = end()"| INS
    PF -->|"pos = begin()"| INS
    CLR -->|"循环 begin()..end()"| ERS
    PPB -->|"pos = --end()"| ERS
    PPF -->|"pos = begin()"| ERS

    INS --> N_NEW
    ERS --> N_DEL
```

> [!TIP]
> `size()` 直接返回 `_size`；迭代器的解引用（`*`、`->`）与比较（`==`、`!=`）均为无下游调用的叶子操作，已在第 3 节与第 5 节单独展开。

---

## 2. 哨兵循环双向链表内存拓扑

对应源码：[list()](list.h#L124-L129) · [begin() / end()](list.h#L190-L211)

```mermaid
flowchart LR
    subgraph Empty["空表状态 (_size == 0)"]
        E_H["哨兵节点 _head (end() == begin())"]
        E_H -->|"_next"| E_H
        E_H -->|"_prev"| E_H
    end

    subgraph NonEmpty["非空状态 (_size == 2: N1, N2)"]
        H["哨兵 _head (end())"]
        N1["节点 N1 (begin())"]
        N2["节点 N2 (--end())"]
        H -->|"_next"| N1
        N1 -->|"_next"| N2
        N2 -->|"_next"| H
        H -->|"_prev"| N2
        N2 -->|"_prev"| N1
        N1 -->|"_prev"| H
    end
```

---

## 3. 数据节点与迭代器内部流程

### 3.1 `list_node` 节点构造

对应源码：[list_node::list_node](list.h#L21-L25)

```mermaid
flowchart TD
    S(["进入 list_node(const T#38; x = T())"])
    A["若未传参，构造默认临时值 T()"]
    B["成员初始化 _data(x)（拷贝构造数据）"]
    C["成员初始化 _next = nullptr"]
    D["成员初始化 _prev = nullptr"]
    E(["节点构造完成，等待挂入链表"])

    S --> A --> B --> C --> D --> E
```

### 3.2 迭代器类型萃取与实例化

对应源码：[_list_iterator](list.h#L32-L44) · [iterator / const_iterator typedef](list.h#L121-L122)

```mermaid
flowchart TD
    T(["list#60;T#62; 实例化迭代器别名"])
    B1{"需要可读可写还是只读？"}
    I1["iterator = _list_iterator#60;T, T#38;, T*#62;"]
    I2["const_iterator = _list_iterator#60;T, const T#38;, const T*#62;"]
    M["内部统一类型别名：Node = list_node#60;T#62;, Self = 当前特化类型"]
    TR["对外标准算法 Traits：iterator_category = bidirectional_iterator_tag, value_type = T, difference_type = ptrdiff_t"]
    R1["reference = T#38;, pointer = T*（支持 *it = val 修改元素）"]
    R2["reference = const T#38;, pointer = const T*（*it = val 编译报错）"]

    T --> B1
    B1 -->|"普通 iterator"| I1 --> R1 --> M --> TR
    B1 -->|"只读 const_iterator"| I2 --> R2 --> M --> TR
```

### 3.3 迭代器构造、访问与移动、比较操作

对应源码：[_list_iterator 成员函数](list.h#L47-L108)

```mermaid
flowchart TD
    subgraph Ctor["构造 _list_iterator(Node* node = nullptr)"]
        C_S(["开始"]) --> C_1["_node = node"] --> C_E(["完成"])
    end

    subgraph Access["元素访问 (const 成员函数不移动 _node)"]
        D_S(["operator*() const"]) --> D_1["读取 _node-#62;_data"] --> D_E(["返回 Ref（T#38; 或 const T#38;）"])
        P_S(["operator-#62;() const"]) --> P_1["调用 std::addressof(_node-#62;_data) 避开重载 operator#38;"] --> P_E(["返回 Ptr（T* 或 const T*）"])
    end

    subgraph PreMove["前置移动 (++it / --it)"]
        PI_S(["operator++()"]) --> PI_1["_node = _node-#62;_next"] --> PI_E(["return *this (Self#38;)"])
        PD_S(["operator--()"]) --> PD_1["_node = _node-#62;_prev"] --> PD_E(["return *this (Self#38;)"])
    end

    subgraph PostMove["后置移动 (it++ / it--)"]
        POI_S(["operator++(int)"]) --> POI_1["Self old = *this（保存当前位置副本）"] --> POI_2["调用 ++(*this) 向前走一步"] --> POI_E(["return old（按值返回旧位置）"])
        POD_S(["operator--(int)"]) --> POD_1["Self old = *this（保存当前位置副本）"] --> POD_2["调用 --(*this) 向后退一步"] --> POD_E(["return old（按值返回旧位置）"])
    end

    subgraph Cmp["位置比较（比较节点地址而非 _data 值）"]
        EQ_S(["operator==(const Self#38; it) const"]) --> EQ_1(["return _node == it._node"])
        NE_S(["operator!=(const Self#38; it) const"]) --> NE_1(["return _node != it._node"])
    end
```

---

## 4. `list` 构造、拷贝、赋值与析构流程

### 4.1 默认构造 `list()`

对应源码：[list()](list.h#L124-L129)

```mermaid
flowchart TD
    S(["调用 list()"])
    A["类内默认成员初始化：_size = 0"]
    B["分配哨兵节点：_head = new Node（调用默认 T()）"]
    C["哨兵前驱后继自环：_head-#62;_next = _head"]
    D["_head-#62;_prev = _head"]
    E(["空双向循环链表就绪"])

    S --> A --> B --> C --> D --> E
```

### 4.2 初始化列表构造 `list(std::initializer_list<T> il)`

对应源码：[list(std::initializer_list<T>)](list.h#L134-L144)

```mermaid
flowchart TD
    S(["调用 list(std::initializer_list#60;T#62; il)"])
    A["类内默认成员初始化：_size = 0"]
    B["分配并初始化哨兵：_head = new Node"]
    C["_head-#62;_next = _head 且 _head-#62;_prev = _head"]
    D["进入范围 for：取 il 起始位置"]
    E{"是否还有未复制的元素？"}
    F["取当前只读引用 const T#38; x"]
    G["调用 push_back(x)（内部 insert(end(), x) 并 ++_size）"]
    H["步进到 il 下一元素"]
    I(["构造完成，所有元素均已深拷贝到独立节点"])

    S --> A --> B --> C --> D --> E
    E -->|"是"| F --> G --> H --> E
    E -->|"否"| I
```

### 4.3 拷贝构造 `list(const list& lt)`

对应源码：[list(const list&)](list.h#L149-L160)

```mermaid
flowchart TD
    S(["调用拷贝构造 list(const list#38; lt)"])
    A["类内默认成员初始化：_size = 0"]
    B["新建本对象独立哨兵：_head = new Node"]
    C["_head-#62;_next = _head 且 _head-#62;_prev = _head"]
    D["获取源表只读起点：const_iterator it = lt.begin()"]
    E{"it != lt.end() ？"}
    F["解引用 *it 并调用 push_back(*it) 新建节点尾插"]
    G["执行 ++it 移动到源表下一节点"]
    H(["深拷贝构造完成（新旧链表节点完全隔离）"])

    S --> A --> B --> C --> D --> E
    E -->|"是"| F --> G --> E
    E -->|"否"| H
```

### 4.4 拷贝赋值 `operator=(const list& lt)`

对应源码：[operator=](list.h#L167-L179)

```mermaid
flowchart TD
    S(["调用 operator=(const list#38; lt)"])
    A{"自赋值检查：this != #38;lt ？"}
    B["跳过操作（防止 clear() 清空自身源数据）"]
    C["调用 clear() 释放原表所有元素节点，保留 _head 并使 _size 归 0"]
    D["const_iterator it = lt.begin()"]
    E{"it != lt.end() ？"}
    F["push_back(*it) 为当前表新建节点并递增 _size"]
    G["++it"]
    H(["return *this（支持 a = b = c 链式赋值）"])

    S --> A
    A -->|"否（自赋值）"| B --> H
    A -->|"是"| C --> D --> E
    E -->|"是"| F --> G --> E
    E -->|"否"| H
```

### 4.5 析构函数 `~list()`

对应源码：[~list()](list.h#L182-L187)

```mermaid
flowchart TD
    S(["对象离开作用域，触发 ~list()"])
    A["调用 clear() 逐个 delete 所有元素节点（_size 归 0）"]
    B["释放哨兵节点：delete _head"]
    C["指针置空：_head = nullptr"]
    D(["析构完成，无内存泄漏"])

    S --> A --> B --> C --> D
```

---

## 5. 定位与容量接口

对应源码：[begin / end](list.h#L190-L211) · [size](list.h#L216-L219)

```mermaid
flowchart LR
    subgraph BeginFlow["begin() / begin() const"]
        B1(["调用 begin()"]) --> B2["读取 _head-#62;_next"] --> B3{"调用对象是否为 const ？"}
        B3 -->|"非 const"| B4(["返回 iterator(_head-#62;_next)"])
        B3 -->|"const"| B5(["返回 const_iterator(_head-#62;_next)"])
    end

    subgraph EndFlow["end() / end() const"]
        E1(["调用 end()"]) --> E2["读取哨兵指针 _head"] --> E3{"调用对象是否为 const ？"}
        E3 -->|"非 const"| E4(["返回 iterator(_head)"])
        E3 -->|"const"| E5(["返回 const_iterator(_head)"])
    end

    subgraph SizeFlow["size() const"]
        S1(["调用 size()"]) --> S2(["直接返回 _size，时间复杂度 O(1)"])
    end
```

---

## 6. 核心节点增删流程（含指针接线顺序）

### 6.1 任意位置前插入 `insert(iterator pos, const T& x)`

对应源码：[insert](list.h#L223-L236)

> [!TIP]
> 当传入 `pos == end()` 时，`cur` 为 `_head`，`prev` 为尾节点 `_head->_prev`，因此天然等价于尾插；空表时 `begin() == end()`，`prev` 和 `cur` 均为 `_head`，同样成立。

```mermaid
flowchart TD
    S(["调用 insert(iterator pos, const T#38; x)"])
    A["定位目标节点：Node* cur = pos._node"]
    B["记录前驱节点：Node* prev = cur-#62;_prev"]
    C["分配并初始化新节点：Node* newNode = new Node(x)"]
    D["先接新节点自身前驱：newNode-#62;_prev = prev"]
    E["再接新节点自身后继：newNode-#62;_next = cur"]
    F["修改左邻后继指向新节点：prev-#62;_next = newNode"]
    G["修改右邻前驱指向新节点：cur-#62;_prev = newNode"]
    H["维护元素计数器：++_size"]
    I(["返回新元素迭代器：return iterator(newNode)"])

    S --> A --> B --> C --> D --> E --> F --> G --> H --> I
```

### 6.2 删除指定节点 `erase(iterator pos)`

对应源码：[erase](list.h#L239-L251)

> [!WARNING]
> 前置条件：`pos` 必须指向有效元素节点，**不可为 `end()`**（哨兵节点）。必须先保存 `next = cur->_next` 并完成前后节点重连，**最后才能 `delete cur`**，否则释放后无法读取 `cur->_next`。

```mermaid
flowchart TD
    S(["调用 erase(iterator pos)（要求 pos != end()）"])
    A["定位待删节点：Node* cur = pos._node"]
    B["缓存前驱节点：Node* prev = cur-#62;_prev"]
    C["缓存后继节点：Node* next = cur-#62;_next"]
    D["前驱跨过 cur 指向后继：prev-#62;_next = next"]
    E["后继跨过 cur 指向前驱：next-#62;_prev = prev"]
    F["安全释放已断链节点：delete cur"]
    G["维护元素计数器：--_size"]
    H(["返回下一有效位置：return iterator(next)"])

    S --> A --> B --> C --> D --> E --> F --> G --> H
```

---

## 7. 两端便捷操作与清空流程

### 7.1 `push_back`、`push_front`、`pop_back`、`pop_front`

对应源码：[push/pop 系列](list.h#L254-L279)

```mermaid
flowchart TD
    subgraph PushBack["尾插 push_back(const T#38; x)"]
        PB1(["push_back(x)"]) --> PB2["调用 end() 获取哨兵迭代器"] --> PB3["调用 insert(end(), x)"] --> PB4(["返回 void"])
    end

    subgraph PushFront["头插 push_front(const T#38; x)"]
        PF1(["push_front(x)"]) --> PF2["调用 begin() 获取首元素迭代器"] --> PF3["调用 insert(begin(), x)"] --> PF4(["返回 void"])
    end

    subgraph PopBack["尾删 pop_back()（前置条件：链表非空）"]
        PPB1(["pop_back()"]) --> PPB2["iterator it = end()"] --> PPB3["--it（从哨兵退到尾元素）"] --> PPB4{"链表是否原本为空？"}
        PPB4 -->|"非空（正常）"| PPB5["erase(it) 删除尾元素并 --_size"] --> PPB6(["返回 void"])
        PPB4 -->|"空表（未定义行为）"| PPB7(["警告：it 仍为 _head，将误删哨兵"])
    end

    subgraph PopFront["头删 pop_front()（前置条件：链表非空）"]
        PPF1(["pop_front()"]) --> PPF2["取得 begin()"] --> PPF3{"链表是否原本为空？"}
        PPF3 -->|"非空（正常）"| PPF4["erase(begin()) 删除首元素并 --_size"] --> PPF5(["返回 void"])
        PPF3 -->|"空表（未定义行为）"| PPF6(["警告：begin() == end()，将误删哨兵"])
    end
```

### 7.2 `clear()` 清空元素节点

对应源码：[clear](list.h#L283-L290)

```mermaid
flowchart TD
    S(["调用 clear()"])
    A["获取起始遍历位置：iterator it = begin()"]
    B{"循环条件：it != end() ？"}
    C["调用 it = erase(it)（释放当前节点、--_size 并接住下一位置）"]
    D(["结束：所有元素已释放，_size == 0，哨兵 _head 保留自环可继续使用"])

    S --> A --> B
    B -->|"是（未到哨兵）"| C --> B
    B -->|"否（it 已回到 _head）"| D
```

---

## 8. 典型端到端执行流示例

以 `list<int> a{1, 2}; a.push_front(0); a.clear();` 为例，串联构造、头插、清空与析构的完整生命周期：

```mermaid
flowchart TD
    E1(["list#60;int#62; a{1, 2}"])
    E2["初始化 _size = 0，new Node 建哨兵 _head 并自环"]
    E3["遍历 il：push_back(1) → insert(end(), 1)，_size = 1"]
    E4["遍历 il：push_back(2) → insert(end(), 2)，_size = 2"]
    E5["a.push_front(0) → insert(begin(), 0)，链表为 [0, 1, 2]，_size = 3"]
    E6["a.clear()：it = begin()"]
    E7{"it != end() ？"}
    E8["it = erase(it)（依次删除 0、1、2，_size 递减至 0）"]
    E9["clear() 结束：仅剩哨兵 _head，a 仍可安全 push"]
    E10["离开作用域 ~list()：再调 clear()（立即跳过循环）→ delete _head → _head = nullptr"]
    E11(["生命周期结束"])

    E1 --> E2 --> E3 --> E4 --> E5 --> E6 --> E7
    E7 -->|"是"| E8 --> E7
    E7 -->|"否"| E9 --> E10 --> E11
```
