# C++ 优先队列（Priority Queue）学习笔记

> 本文整理 C++20 STL 中 `std::priority_queue` 的核心原理、二叉堆操作、仿函数比较器机制与工程实践，并结合本章 [src/priority_queue.h](src/priority_queue.h) 的 `XY::priority_queue` 模拟实现与 [main.cpp](main.cpp) 示例进行说明。

---

## 1. 什么是优先队列？

**优先队列（Priority Queue）**与普通队列（`std::queue`，先进先出 FIFO）不同：元素并非按入队先后顺序出队，而是**每次取出的都是当前优先级最高的元素**。

在 C++ STL 中，`std::priority_queue` 定义在 `<queue>` 头文件中，它和 `std::stack`、`std::queue` 一样属于**容器适配器（Container Adapter）**：

- **不直接管理内存**：内部持有一个底层容器成员 `_con`（默认为 `std::vector<T>`）和一个比较器成员 `_comp`（默认为 `std::less<T>`）。
- **封装并限制接口**：对外只暴露入堆（`push`）、出堆（`pop`）和查看堆顶（`top`），屏蔽了任意位置增删接口。
- **不提供迭代器**：为了防止外部通过迭代器遍历并随意修改内部元素而破坏堆结构，`priority_queue` **没有 `begin()` / `end()`**，因此**不能使用范围 `for` 遍历**。

模板声明形式如下：

```cpp
template <
    class T,
    class Container = std::vector<T>,
    class Compare = std::less<T>
> class priority_queue;
```

---

## 2. 底层原理：完全二叉树与二叉堆

`priority_queue` 的核心数据结构是**二叉堆（Binary Heap）**。二叉堆在逻辑上是一棵**完全二叉树**，在物理上直接存放在**连续数组**（如 `std::vector`）中，不需要额外的左右子节点指针。

### 2.1 下标映射关系（从 `0` 开始编号）

假设底层容器共有 `n` 个元素，对于下标为 `i` 的节点：

- **左子节点下标**：`2 * i + 1`（存在条件：`2 * i + 1 < n`）
- **右子节点下标**：`2 * i + 2`（存在条件：`2 * i + 2 < n`）
- **父节点下标**：`(i - 1) / 2`（前提：`i > 0`）
- **最后一个非叶子节点下标**：`(n - 2) / 2`（前提：`n >= 2`，即最后一个节点 `n - 1` 的父节点）

```text
物理数组（vector）: [ 90 | 68 | 54 | 43 | 23 | 1 ]
下标:                0    1    2    3    4    5

逻辑完全二叉树（大顶堆）:
             90 (0)
           /        \
        68 (1)      54 (2)
       /     \     /
    43 (3) 23 (4) 1 (5)
```

### 2.2 大顶堆与小顶堆

- **大顶堆（Max-Heap）**：每个节点的值都 **不小于** 其左右子节点的值，堆顶（下标 `0`）始终是最大值。
- **小顶堆（Min-Heap）**：每个节点的值都 **不大于** 其左右子节点的值，堆顶（下标 `0`）始终是最小值。

> 注意：堆只保证“父节点与子节点之间的局部偏序关系”，**不保证兄弟节点之间或整段数组完全有序**。

---

## 3. 核心算法与复杂度分析

结合 [src/priority_queue.h](src/priority_queue.h) 中的 `XY::priority_queue` 实现，优先队列主要依赖两个调整算法与一个建堆过程：

### 3.1 向上调整（`adjust_up`）——用于 `push`

插入新元素时，先尾插到底层容器末尾（`child = size() - 1`），再不断与其父节点 `parent = (child - 1) / 2` 比较；如果父节点优先级低于新节点，则交换两者并继续向上比较，直到满足堆序或到达堆顶（`child == 0`）。

- **时间复杂度**：最多沿树高移动，为 $O(\log N)$。

### 3.2 向下调整（`adjust_down`）——用于 `pop` 与建堆

堆顶元素不能直接头删（头删会导致数组元素整体前移 $O(N)$ 且树形映射全乱）。标准做法是：

1. 将堆顶（`front()`）与堆尾（`back()`）交换；
2. 删除末尾元素（`pop_back()`，$O(1)$）；
3. 从堆顶下标 `0` 开始向下调整：选出左右孩子中优先级更高的一方，若父节点优先级低于该孩子，则交换并继续向下比较，直到恢复堆序。

- **时间复杂度**：最多沿树高移动，为 $O(\log N)$。

### 3.3 建堆（`make_heap`）为什么是 $O(N)$ 而不是 $O(N \log N)$？

用已有区间或容器构造优先队列时，有两种建堆方式：

1. **自顶向下逐个插入（`adjust_up`）**：第 $k$ 个元素最多上浮 $\log k$ 层，总复杂度为 $O(N \log N)$。
2. **自底向上向下调整（`adjust_down`）**：叶子节点本身已满足堆序，只需从**最后一个非叶子节点** `(n - 2) / 2` 开始，倒序对每个节点调用 `adjust_down`，直到根节点 `0`。
   - 越靠底层的节点数量越多，但可下沉的层数极少；越靠顶层的节点可下沉层数多，但节点数量极少（根节点只有 1 个）。
   - 累加求和后，总调整次数严格小于 $2N$，因此时间复杂度为 **$O(N)$**。

> 代码技巧（见 [src/priority_queue.h](src/priority_queue.h#L171-L172)）：因为 `size_type` 是无符号整数，写 `for (size_type parent = (n - 2) / 2; parent >= 0; --parent)` 会导致 `0` 再减 `1` 发生无符号下溢死循环。写成：
> ```cpp
> for (size_type parent = (n - 2) / 2 + 1; parent-- > 0; )
>     adjust_down(parent);
> ```
> 可以安全地从 `(n - 2) / 2` 递减处理到 `0` 后正常退出循环。

### 3.4 操作复杂度汇总

| 操作 | 时间复杂度 | 说明 |
| --- | --- | --- |
| `top()` | $O(1)$ | 直接返回 `_con.front()` |
| `push(x)` | $O(\log N)$ | 尾插 + `adjust_up` |
| `pop()` | $O(\log N)$ | 交换首尾 + 尾删 + `adjust_down` |
| 区间 / 容器构造建堆 | $O(N)$ | 从最后一个非叶子节点起依次 `adjust_down` |
| `empty()` / `size()` | $O(1)$ | 直接转发给底层容器 |

---

## 4. 仿函数（Functor）与比较器机制

### 4.1 什么是仿函数？

**仿函数**（更标准的说法是**函数对象**，Function Object）本质上是**重载了函数调用运算符 `operator()` 的类或结构体对象**，用起来像调用函数一样，但本身是一个类实例：

```cpp
template<class T>
struct less
{
    bool operator()(const T& x, const T& y) const { return x < y; }
};

template<class T>
struct greater
{
    bool operator()(const T& x, const T& y) const { return x > y; }
};
```

相比传统函数指针，仿函数有三个明显优势：

1. **类型可作为模板参数**：`priority_queue` 的第三个模板参数 `Compare` 需要传入一个类型（如 `XY::greater<int>`），方便在类内直接持有成员 `_comp`。
2. **便于内联优化**：编译期即可确定调用目标，`_comp(...)` 容易被内联展开，减少函数指针间接调用开销。
3. **可以携带状态**：类对象可以拥有成员变量（如动态阈值、排序权重等），普通函数无法保存实例状态。

### 4.2 为什么 `less` 是大顶堆，`greater` 是小顶堆？

这是初学者最容易混淆的地方——在 `std::sort` 中 `std::less` 是升序、`std::greater` 是降序，但在 `priority_queue` 中却正好相反：

- 在堆调整逻辑中，比较器的语义是：**`_comp(a, b) == true` 表示“元素 `a` 的优先级低于元素 `b`”**。
- 当 `Compare` 为 `less<T>` 时：
  ```cpp
  if (_comp(_con[parent], _con[child])) // 等价于 _con[parent] < _con[child]
      std::swap(_con[parent], _con[child]);
  ```
  只要父节点**小于**子节点，就把更大的子节点交换上去，因此最大值浮到堆顶，形成**大顶堆**。
- 当 `Compare` 为 `greater<T>` 时：
  `_comp(_con[parent], _con[child])` 等价于 `_con[parent] > _con[child]`，父节点**大于**子节点时交换，最小值浮到堆顶，形成**小顶堆**。

### 4.3 自定义类型与自定义比较器

对于自定义结构体（或指针类型，直接用默认 `<` 会比较指针地址而不是指向的对象值），通常有两种写法：

1. **在结构体内部重载 `<` / `>`**：适用于有唯一自然排序规则的类型。
2. **单独编写仿函数类（或传 Lambda）**：适用于多种排序维度或指针解引用比较场景：

```cpp
struct Task
{
    int priority;
    std::string name;
};

struct TaskGreater
{
    bool operator()(const Task& lhs, const Task& rhs) const
    {
        return lhs.priority > rhs.priority; // priority 数值越小越优先出堆
    }
};

XY::priority_queue<Task, std::vector<Task>, TaskGreater> task_pq;
```

若使用 Lambda 表达式，可以通过接收 `comp` 参数的构造函数传入：

```cpp
auto cmp = [](const Task& a, const Task& b) { return a.priority > b.priority; };
XY::priority_queue<Task, std::vector<Task>, decltype(cmp)> pq(cmp);
```

---

## 5. 常用接口与使用细节

### 5.1 成员类型与常见接口

| 分类 | 成员（`XY::priority_queue` / `std::priority_queue`） | 说明 |
| --- | --- | --- |
| 成员类型 | `value_type` / `reference` / `const_reference` / `size_type` / `container_type` / `value_compare` | 与底层容器及比较器类型保持一致，方便泛型代码萃取 |
| 构造函数 | 默认构造、指定 `comp`、已有容器拷贝、`initializer_list`、迭代器区间 `[first, last)` | 非空构造会自动调用 `make_heap()` |
| 元素访问 | `top()` | 返回堆顶元素的 `const_reference` |
| 修改器 | `push(const T&)`、`push(T&&)`、`pop()`、`swap()`（`std::priority_queue` 另有 `emplace()`） | `XY::priority_queue` 还额外提供了 `clear()` |
| 容量 | `empty()`、`size()` | 时间复杂度 $O(1)$ |

### 5.2 容易踩坑的细节

1. **切换小顶堆必须写全前两个模板参数**
   ```cpp
   // 正确：显式写出容器类型 std::vector<int>
   XY::priority_queue<int, std::vector<int>, XY::greater<int>> min_pq;
   ```
2. **`top()` 只返回 `const` 引用**
   标准库和 `XY::priority_queue` 都只提供 `const_reference top() const`。如果允许通过 `top()` 直接修改堆顶元素，堆序性质会被破坏且无法触发调整。
3. **`pop()` 无返回值，且调用 `top()` / `pop()` 前必须非空**
   标准库的惯例是先 `top()` 读取再 `pop()` 弹出，这样能避免按值返回时拷贝抛异常导致元素丢失；在空队列上调用 `top()` 或 `pop()` 属于未定义行为。
4. **`typedef typename` 与现代 C++ `using` 替代**
   在类模板里从依赖类型 `Container` 中取嵌套类型时，C++17 及以前必须加 `typename`（如 `typedef typename Container::value_type value_type;`）。现代 C++ 通常改用可读性更好的 `using` 别名：
   ```cpp
   using value_type = typename Container::value_type;
   ```
   C++20 起在此类别名上下文中也可进一步省略 `typename`（`using value_type = Container::value_type;`），但保留 `typename` 更有利于兼容旧标准。
5. **`swap` 与 ADL**
   [src/priority_queue.h](src/priority_queue.h#L107-L116) 中显式调用了 `std::swap(_con, other._con)`。若 `Container` 或 `Compare` 是带有自定义 `swap` 重载的类型，应采用 ADL 两步法：
   ```cpp
   using std::swap;
   swap(_con, other._con);
   swap(_comp, other._comp);
   ```

---

## 6. 底层容器选型：`vector` vs `deque` vs `list`

| 容器 | 随机访问 | 缓存友好度 | 能否作为 `priority_queue` 底层容器 |
| --- | --- | --- | --- |
| `std::vector`（默认） | $O(1)$（连续内存直接寻址） | **高** | **可以（推荐）** |
| `std::deque` | $O(1)$（需跨分段缓冲区两次寻址，略慢） | 中等 | 可以 |
| `std::list` | 不支持随机访问 | 低 | **不可以** |

- **为什么默认选 `std::vector` 而不是 `std::deque`？**
  `stack` 和 `queue` 需要 `deque` 是因为 `queue` 需要 $O(1)$ 头删且不需要随机访问；而 `priority_queue` 只需尾插、尾删，且堆调整全程高频按下标跳跃访问 `2*i+1`、`(i-1)/2`。`std::vector` 内存完全连续，下标寻址最快、CPU 缓存命中率最高，因此成为默认底层容器。

---

## 7. 典型应用场景

- **Top-K 问题**：
  - 求海量数据中**最大的 K 个元素**（或第 K 大元素）：维护一个大小为 $K$ 的**小顶堆**。堆顶是这 $K$ 个元素中的最小值（门槛），新元素比堆顶大就替换堆顶并下沉，最终时间复杂度 $O(N \log K)$、空间复杂度 $O(K)$。
  - 求**最小的 K 个元素**（或第 K 小元素）：维护大小为 $K$ 的**大顶堆**。
- **堆排序**：原地建堆后循环交换堆顶与堆尾并缩减堆范围，时间复杂度 $O(N \log N)$，空间复杂度 $O(1)$（不稳定排序）。
- **多路归并**：合并 $K$ 个有序链表/有序数组，用小顶堆维护每路当前最小节点。
- **图论与调度**：Dijkstra 单源最短路、Prim 最小生成树、操作系统任务/定时器优先级调度。
- **动态中位数（对顶堆）**：用大顶堆存较小的一半、小顶堆存较大的一半，保持两堆大小差不超过 1，即可 $O(1)$ 查询中位数。
