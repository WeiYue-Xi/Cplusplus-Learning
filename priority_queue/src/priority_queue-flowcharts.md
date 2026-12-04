# `XY::priority_queue` 头文件详细流程图

本文档基于 [priority_queue.h](priority_queue.h)（命名空间 `XY`）制作，覆盖头文件的类模板结构、函数调用总览、堆的内存与树形映射、构造家族以及每个成员函数与核心堆算法的详细执行流程。

> [!NOTE]
> 头文件依赖标准库 `<cstddef>`、`<initializer_list>`、`<type_traits>`、`<utility>`、`<vector>`，自行实现了比较器仿函数 `XY::less` 与 `XY::greater`（不依赖 `<functional>`），并以此构建堆适配器 `XY::priority_queue<T, Container, Compare>`。

---

## 1. 头文件整体架构与调用总览

### 1.1 类模板结构与关系

对应源码：[XY::less](priority_queue.h#L23-L27) · [XY::greater](priority_queue.h#L29-L33) · [XY::priority_queue](priority_queue.h#L40-L177)

```mermaid
classDiagram
    class less~T~ {
        +operator()(const T& x, const T& y) bool
    }

    class greater~T~ {
        +operator()(const T& x, const T& y) bool
    }

    class priority_queue~T, Container, Compare~ {
        +typedef value_type
        +typedef reference
        +typedef const_reference
        +typedef size_type
        +typedef container_type
        +typedef value_compare
        -Container _con
        -Compare _comp
        +priority_queue()
        +priority_queue(const Compare& comp)
        +priority_queue(const Container& con, const Compare& comp)
        +priority_queue(initializer_list~value_type~ il, const Compare& comp)
        +priority_queue(InputIt first, InputIt last, const Compare& comp)
        +empty() bool
        +size() size_type
        +top() const_reference
        +push(const value_type& x) void
        +push(value_type&& x) void
        +pop() void
        +clear() void
        +swap(priority_queue& other) void
        +friend swap(priority_queue& lhs, priority_queue& rhs) void
        -adjust_up(size_type child) void
        -adjust_down(size_type parent) void
        -make_heap() void
    }

    priority_queue~T, Container, Compare~ *-- less~T~ : "默认 Compare = less<T>（大顶堆）"
    priority_queue~T, Container, Compare~ ..> greater~T~ : "可选 Compare = greater<T>（小顶堆）"
```

### 1.2 成员函数调用依赖总图

所有非空构造、入堆和出堆操作最终都收敛到 `adjust_up` 与 `adjust_down` 两个堆调整原语，以及底层容器 `_con` 和比较器 `_comp`：

```mermaid
flowchart LR
    subgraph Entry["1. 对外入口层"]
        direction TB
        C_EMPTY["priority_queue() / (comp)"]
        C_HEAP["构造(con / il / first..last)"]
        PUSH["push(const T&) / push(T&&)"]
        POP["pop()"]
        FSWAP["friend swap(lhs, rhs)"]
        MSWAP["member swap(other)"]
        READ["empty / size / top / clear"]
    end

    subgraph Core["2. 堆序维护核心层"]
        direction TB
        MK["make_heap()"]
        AU["adjust_up(child)"]
        AD["adjust_down(parent)"]
    end

    subgraph Base["3. 底层成员与比较器"]
        direction TB
        CON["底层容器 _con"]
        COMP["比较仿函数 _comp"]
    end

    C_HEAP -->|"建堆"| MK
    MK -->|"倒序下沉"| AD

    PUSH -->|"1. 尾插"| CON
    PUSH -->|"2. 上浮"| AU

    POP -->|"1. 首尾交换+尾删"| CON
    POP -->|"2. 下沉"| AD

    FSWAP -->|"调用"| MSWAP
    MSWAP -->|"std::swap"| CON
    MSWAP -->|"std::swap"| COMP
    READ -->|"直接转发"| CON

    AU -->|"访问/交换"| CON
    AU -->|"比较"| COMP
    AD -->|"访问/交换"| CON
    AD -->|"比较"| COMP
```

---

## 2. 底层连续数组与完全二叉树拓扑

对应源码：[priority_queue::_con](priority_queue.h#L175) · [adjust_up](priority_queue.h#L126-L141) · [adjust_down](priority_queue.h#L144-L163)

`XY::priority_queue` 将逻辑上的**完全二叉树**按层序直接存储在连续容器 `_con` 中（下标从 `0` 开始），节点间的父子定位完全由算术运算完成：

```text
物理数组 _con（size = n = 6）:
下标:    0      1      2      3      4      5
内容:  [ 90  |  68  |  54  |  43  |  23  |  1 ]
        ▲      ▲      ▲
        │      │      └── 最后一个非叶子节点: (n - 2) / 2 = (6 - 2) / 2 = 2
        │      └───────── 左孩子 2*1+1=3 (43), 右孩子 2*1+2=4 (23)
        └──────────────── 堆顶 front()，左孩子 1 (68), 右孩子 2 (54)
```

```mermaid
flowchart TD
    N0["idx 0（堆顶 front()）"]
    N1["idx 1（left = 2*0+1）"]
    N2["idx 2（right = 2*0+2，last non-leaf = (n-2)/2）"]
    N3["idx 3（left = 2*1+1）"]
    N4["idx 4（right = 2*1+2）"]
    N5["idx 5（left = 2*2+1，数组末尾 back()）"]

    N0 --> N1
    N0 --> N2
    N1 --> N3
    N1 --> N4
    N2 --> N5
```

| 关系 | 计算公式 | 前提 / 边界条件 |
| --- | --- | --- |
| 节点 `i` 的左孩子 | `2 * i + 1` | `2 * i + 1 < n` 时存在 |
| 节点 `i` 的右孩子 | `2 * i + 2` | `2 * i + 2 < n` 时存在 |
| 节点 `i` 的父节点 | `(i - 1) / 2` | `i > 0` 时存在（根节点 `0` 无父节点） |
| 最后一个非叶子节点 | `(n - 2) / 2` | `n >= 2` 时存在（最后一个节点 `n - 1` 的父节点） |

---

## 3. 仿函数比较器流程（`XY::less` 与 `XY::greater`）

对应源码：[XY::less](priority_queue.h#L23-L27) · [XY::greater](priority_queue.h#L29-L33)

在堆调整中，`_comp(a, b)` 返回 `true` 的含义是：**`a` 的优先级低于 `b`**（若 `a` 是父节点、`b` 是子节点，就需要把 `b` 换上去）。

```mermaid
flowchart LR
    START(["比较 _comp(parent, child)"]) --> TYPE{"Compare 模板参数是什么 ?"}

    TYPE -- "默认 XY::less<T>" --> L1["执行 parent < child"]
    L1 -- "true（父 < 子）" --> L2["交换父子：大元素上浮 → 大顶堆"]
    L1 -- "false（父 >= 子）" --> L3["已满足大顶堆序，停止调整"]

    TYPE -- "XY::greater<T>" --> G1["执行 parent > child"]
    G1 -- "true（父 > 子）" --> G2["交换父子：小元素上浮 → 小顶堆"]
    G1 -- "false（父 <= 子）" --> G3["已满足小顶堆序，停止调整"]
```

---

## 4. 构造函数家族流程图

对应源码：[构造函数](priority_queue.h#L53-L76)

### 4.1 五个构造入口的总分发

```mermaid
flowchart LR
    CALL(["构造 XY::priority_queue"]) --> ARG{"传入什么实参 ?"}

    ARG -- "无参数" --> C1["priority_queue() = default：_con、_comp 默认初始化"]
    ARG -- "仅传 comp" --> C2["explicit priority_queue(comp)：_con 默认为空，保存 _comp"]
    ARG -- "传底层容器 con" --> C3["explicit priority_queue(con, comp)：拷贝 _con，保存 _comp"]
    ARG -- "传花括号列表 il" --> C4["priority_queue(il, comp)：用 il 构造 _con，保存 _comp"]
    ARG -- "传迭代器区间" --> C5["priority_queue(first, last, comp)：区间构造 _con，保存 _comp"]

    C1 --> DONE1(["完成：空堆"])
    C2 --> DONE1
    C3 --> MH["调用 make_heap() 整体堆化"]
    C4 --> MH
    C5 --> MH
    MH --> DONE2(["完成：合法堆"])
```

> [!IMPORTANT]
> 单参数形式的 `priority_queue(const Compare&)` 与 `priority_queue(const Container&, ...)` 都带了 `explicit`，防止发生意外的隐式类型转换；而 `std::initializer_list<value_type>` 版本**没有**加 `explicit`，支持 `XY::priority_queue<int> pq = {1, 2, 3};` 这类写法。

---

## 5. 入堆与出堆流程

### 5.1 `push(const value_type&)` 与 `push(value_type&&)`

对应源码：[push](priority_queue.h#L85-L95)

```mermaid
flowchart TD
    START(["调用 push(x)"]) --> OVERLOAD{"实参值类别 ?"}
    OVERLOAD -- "左值（const value_type&）" --> COPY["_con.push_back(x)（拷贝尾插）"]
    OVERLOAD -- "右值（value_type&&）" --> MOVE["_con.push_back(std::move(x))（移动尾插）"]
    COPY --> UP["调用 adjust_up(_con.size() - 1)"]
    MOVE --> UP
    UP --> END(["结束：新元素已处于合法堆位置"])
```

### 5.2 `pop()` 出堆流程

对应源码：[pop](priority_queue.h#L98-L103)

```mermaid
flowchart TD
    START(["开始 pop()（前置条件: !empty()）"]) --> SWAP["std::swap(_con.front(), _con.back())：堆顶与堆尾交换"]
    SWAP --> POPB["_con.pop_back()：移除原堆顶元素"]
    POPB --> DOWN["调用 adjust_down(0)：新堆顶从下标 0 开始下沉"]
    DOWN --> END(["结束：剩余元素重新满足堆序"])
```

> [!TIP]
> 当队列原本只有 1 个元素时：`std::swap(_con.front(), _con.back())` 自身与自身交换，`_con.pop_back()` 后 `_con` 变为空，随后 `adjust_down(0)` 中 `child = 1` 不满足 `child < 0`，循环一次都不执行即直接返回，过程安全无越界。

---

## 6. 核心堆调整与建堆算法详细流程

### 6.1 `adjust_up(size_type child)` 向上调整

对应源码：[adjust_up](priority_queue.h#L126-L141)

```mermaid
flowchart TD
    START(["开始 adjust_up(child)"]) --> LOOP{"child > 0 ?"}
    LOOP -- "否（已到达根节点 0）" --> DONE(["结束向上调整"])
    LOOP -- "是" --> PARENT["计算 parent = (child - 1) / 2"]
    PARENT --> CMP{"_comp(_con[parent], _con[child]) ?"}
    CMP -- "true（父优先级低于子）" --> SWP["std::swap(_con[parent], _con[child])"]
    SWP --> MOVE["child = parent（继续向上层检查）"]
    MOVE --> LOOP
    CMP -- "false（父优先级已不低于子）" --> BRK["break（提前终止）"]
    BRK --> DONE
```

**走查示例（大顶堆 `XY::less`，向 `[90, 68, 54, 43, 23]` 尾插 `80`）：**

1. 尾插后 `_con = [90, 68, 54, 43, 23, 80]`，`child = 5`。
2. `parent = (5 - 1) / 2 = 2`（值 `54`）：`_comp(54, 80)` 为 `true` → 交换得 `[90, 68, 80, 43, 23, 54]`，`child = 2`。
3. `parent = (2 - 1) / 2 = 0`（值 `90`）：`_comp(90, 80)` 为 `false` → `break`，调整完成。

---

### 6.2 `adjust_down(size_type parent)` 向下调整

对应源码：[adjust_down](priority_queue.h#L144-L163)

```mermaid
flowchart TD
    START(["开始 adjust_down(parent)"]) --> INIT["n = _con.size(); child = parent * 2 + 1（先假设左孩子更优）"]
    INIT --> LOOP{"child < n ?"}
    LOOP -- "否（parent 已是叶子节点）" --> DONE(["结束向下调整"])
    LOOP -- "是" --> HASR{"右孩子存在且更优 ?（child + 1 < n && _comp(_con[child], _con[child + 1])）"}
    HASR -- "是" --> INC["++child（改选右孩子）"]
    HASR -- "否" --> CMP
    INC --> CMP{"_comp(_con[parent], _con[child]) ?"}
    CMP -- "true（父优先级低于更优孩子）" --> SWP["std::swap(_con[parent], _con[child])"]
    SWP --> STEP["parent = child; child = parent * 2 + 1（继续向下一层）"]
    STEP --> LOOP
    CMP -- "false（父已不低于两个孩子）" --> BRK["break（提前终止）"]
    BRK --> DONE
```

**走查示例（大顶堆 `[90, 68, 80, 43, 23, 54]` 执行 `pop()`）：**

1. 交换堆顶 `90` 与堆尾 `54` 并尾删后：`_con = [54, 68, 80, 43, 23]`，`n = 5`，`parent = 0`，`child = 1`。
2. 比较左右孩子 `child=1 (68)` 与 `child+1=2 (80)`：`_comp(68, 80)` 为 `true` → `++child` 选中右孩子 `child = 2 (80)`。
3. 比较父节点 `0 (54)` 与孩子 `2 (80)`：`_comp(54, 80)` 为 `true` → 交换得 `[80, 68, 54, 43, 23]`，`parent = 2`，`child = 5`。
4. `child (5) < n (5)` 为 `false`，退出循环。

---

### 6.3 `make_heap()` 自底向上 $O(N)$ 建堆

对应源码：[make_heap](priority_queue.h#L166-L173)

```mermaid
flowchart TD
    START(["开始 make_heap()"]) --> GETN["n = _con.size()"]
    GETN --> SMALL{"n < 2 ?"}
    SMALL -- "是（0 或 1 个元素天然成堆）" --> RET(["直接返回"])
    SMALL -- "否（n >= 2）" --> INIT["parent = (n - 2) / 2 + 1（从最后一个非叶子节点后一位起步）"]
    INIT --> COND{"parent-- > 0 ?"}
    COND -- "否（parent == 0 已处理完毕）" --> DONE(["建堆完成（复杂度 O(n)）"])
    COND -- "是" --> CALL["adjust_down(parent)（当前 parent 已减 1）"]
    CALL --> COND
```

> [!NOTE]
> `for (size_type parent = (n - 2) / 2 + 1; parent-- > 0; )` 利用后置 `parent--` 先判断再减 1：当 `parent` 为 `1` 时判断 `1 > 0` 成立，循环体内 `parent` 变成 `0` 并执行 `adjust_down(0)`；下一轮判断 `0 > 0` 为假后结束，既覆盖了根节点 `0`，又避免了无符号整数 `size_type` 下溢。

---

## 7. 辅助接口与交换流程

对应源码：[empty / size / top / clear](priority_queue.h#L78-L105) · [swap / friend swap](priority_queue.h#L110-L122)

```mermaid
flowchart LR
    subgraph ReadOnly["只读与清空接口（直接操作 _con）"]
        E["empty() → _con.empty()"]
        SZ["size() → _con.size()"]
        T["top() → _con.front()（const_reference）"]
        CL["clear() → _con.clear()"]
    end

    subgraph SwapFlow["交换流程"]
        FS["friend swap(lhs, rhs)"] --> MS["lhs.swap(rhs)"]
        MS --> SW1["std::swap(_con, other._con)"]
        SW1 --> SW2["std::swap(_comp, other._comp)"]
    end
```

- **`top()` 仅提供 `const` 重载**：禁止通过 `pq.top() = ...` 直接改写堆顶值，防止在不触发 `adjust_down` 的情况下破坏堆序。
- **`swap` 的 `noexcept` 传播**：通过 `std::is_nothrow_swappable_v<container_type> && std::is_nothrow_swappable_v<value_compare>` 在编译期推导异常规范；如源码第 107–109 行注释所述，若未来传入带自定义 `swap` 重载的容器或比较器，可改用 `using std::swap; swap(...);` 的 ADL 两步法。

---

## 8. 接口与复杂度速查

| 函数 | 源码位置 | 核心依赖 | 时间复杂度 | 关键约束 / 备注 |
| --- | --- | --- | --- | --- |
| `priority_queue()` / `(comp)` | [L53-L55](priority_queue.h#L53-L55) | 默认构造 | $O(1)$ | 单参数带 `explicit` |
| 容器 / 列表 / 区间构造 | [L58-L76](priority_queue.h#L58-L76) | `make_heap()` | $O(N)$ | 底层自底向上建堆 |
| `empty()` / `size()` | [L78-L80](priority_queue.h#L78-L80) | `_con` | $O(1)$ | `noexcept` |
| `top()` | [L83](priority_queue.h#L83) | `_con.front()` | $O(1)$ | 要求 `!empty()`，仅 `const` 引用 |
| `push(x)`（左值 / 右值） | [L85-L95](priority_queue.h#L85-L95) | `_con.push_back` + `adjust_up` | $O(\log N)$ | 尾插后从 `size - 1` 上浮 |
| `pop()` | [L98-L103](priority_queue.h#L98-L103) | `swap` + `pop_back` + `adjust_down` | $O(\log N)$ | 要求 `!empty()`，无返回值 |
| `clear()` | [L105](priority_queue.h#L105) | `_con.clear()` | $O(N)$ | 清空底层容器 |
| `swap` / `friend swap` | [L110-L122](priority_queue.h#L110-L122) | `std::swap` | 随底层容器（`vector` 为 $O(1)$） | 带条件 `noexcept` |
| `adjust_up` | [L126-L141](priority_queue.h#L126-L141) | `_comp(_con[parent], _con[child])` | $O(\log N)$ | 沿父节点路径上浮 |
| `adjust_down` | [L144-L163](priority_queue.h#L144-L163) | `_comp` 选优子并下沉 | $O(\log N)$ | 注意 `child + 1 < n` 越界检查 |
| `make_heap` | [L166-L173](priority_queue.h#L166-L173) | 倒序调用 `adjust_down` | $O(N)$ | `parent-- > 0` 防无符号下溢 |
