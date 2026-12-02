# C++ 栈和队列（Stack & Queue）学习笔记

> 本文整理 C++20 STL 中容器适配器（`std::stack`、`std::queue`、`std::priority_queue`）以及默认底层容器 `std::deque` 的核心原理、常用接口与模拟实现。

---

## 1. 什么是容器适配器？

在 C++ STL 中，`stack`、`queue` 和 `priority_queue` 并不属于传统意义上的“序列容器”或“关联容器”，而是**容器适配器（Container Adapter）**。

它的核心思想是**适配器模式**：

- **不直接管理底层内存**：适配器内部包含一个现有的序列容器对象（如 `std::deque` 或 `std::vector`），数据实际存放在该底层容器中。
- **封装并限制接口**：通过对底层容器的接口进行组合与屏蔽，对外只暴露符合特定数据结构语义的操作（例如栈只允许在栈顶操作）。
- **不提供迭代器**：为了防止外部直接遍历或修改中间元素而破坏 LIFO / FIFO 或堆序性质，容器适配器均不提供 `begin()`、`end()`，因此**不能使用范围 `for` 遍历**。
- **支持替换底层容器**：通过模板的第二个参数 `Container` 指定底层容器，只要该容器满足适配器所需的接口约束即可。

---

## 2. STL 三种容器适配器总览

| 适配器 | 头文件 | 逻辑结构 | 默认底层容器 | 底层容器必须支持的接口 |
| --- | --- | --- | --- | --- |
| `std::stack<T, Container>` | `<stack>` | 后进先出（LIFO） | `std::deque<T>` | `empty()`、`size()`、`back()`、`push_back()`、`pop_back()` |
| `std::queue<T, Container>` | `<queue>` | 先进先出（FIFO） | `std::deque<T>` | `empty()`、`size()`、`front()`、`back()`、`push_back()`、`pop_front()` |
| `std::priority_queue<T, Container, Compare>` | `<queue>` | 堆（默认大顶堆） | `std::vector<T>` | 随机访问迭代器、`empty()`、`size()`、`front()`、`push_back()`、`pop_back()` |

常见替换限制：

- `std::vector` 没有提供 `pop_front()`，**不能**作为 `std::queue` 的底层容器。
- `std::list` 不支持随机访问迭代器，**不能**作为 `std::priority_queue` 的底层容器。
- `std::stack` 可以使用 `std::deque`、`std::vector` 或 `std::list` 作为底层容器；`std::queue` 可以使用 `std::deque` 或 `std::list`。

---

## 3. `std::stack`（栈）

`std::stack` 遵循**后进先出（Last-In, First-Out，LIFO）**原则，所有插入和删除操作都只在栈顶进行。

### 3.1 常用接口

| 接口 | 作用 |
| --- | --- |
| `push(x)` / `emplace(...)` | 将元素压入栈顶 |
| `pop()` | 弹出栈顶元素（**无返回值**，仅移除） |
| `top()` | 返回栈顶元素的引用 |
| `empty()` | 判断栈是否为空 |
| `size()` | 返回栈中元素个数 |
| `swap(other)` | 与另一个同类型栈交换内容 |

### 3.2 示例

```cpp
#include <iostream>
#include <stack>

int main()
{
    std::stack<int> s1;
    s1.push(1);
    s1.push(3);
    s1.push(2);
    s1.push(4);

    while (!s1.empty())
    {
        std::cout << s1.top() << " ";
        s1.pop();
    }
    return 0;
}
```

输出结果为：`4 2 3 1`。

---

## 4. `std::queue`（队列）

`std::queue` 遵循**先进先出（First-In, First-Out，FIFO）**原则，从队尾入队、从队头出队。

### 4.1 常用接口

| 接口 | 作用 |
| --- | --- |
| `push(x)` / `emplace(...)` | 将元素插入队尾 |
| `pop()` | 移除队头元素（**无返回值**） |
| `front()` | 返回队头元素的引用 |
| `back()` | 返回队尾元素的引用 |
| `empty()` | 判断队列是否为空 |
| `size()` | 返回队列中元素个数 |

### 4.2 示例

```cpp
#include <iostream>
#include <queue>

int main()
{
    std::queue<int> q;
    q.push(1);
    q.push(2);
    q.push(3);

    while (!q.empty())
    {
        std::cout << q.front() << " ";
        q.pop();
    }
    return 0;
}
```

输出结果为：`1 2 3`。

---

## 5. `std::priority_queue`（优先队列）

`std::priority_queue` 定义在 `<queue>` 头文件中，底层基于**堆（Heap）**结构组织元素，默认底层容器为 `std::vector`，默认使用 `std::less<T>` 构建**大顶堆**（每次 `top()` 取到最大元素）。

### 5.1 常用接口

| 接口 | 作用 |
| --- | --- |
| `push(x)` / `emplace(...)` | 插入元素并向上调整维持堆序 |
| `pop()` | 弹出堆顶元素并向下调整维持堆序 |
| `top()` | 返回堆顶元素（优先级最高的元素）的常量引用 |
| `empty()` | 判断是否为空 |
| `size()` | 返回元素个数 |

### 5.2 大顶堆与小顶堆

切换为小顶堆时，需要显式补全第二个（底层容器）与第三个（比较器）模板参数：

```cpp
#include <functional>
#include <iostream>
#include <queue>
#include <vector>

int main()
{
    // 大顶堆（默认）：std::priority_queue<int, std::vector<int>, std::less<int>>
    std::priority_queue<int> max_heap;

    // 小顶堆
    std::priority_queue<int, std::vector<int>, std::greater<int>> min_heap;

    for (int x : {3, 1, 4, 2})
    {
        max_heap.push(x);
        min_heap.push(x);
    }

    std::cout << "max top: " << max_heap.top() << "\n"; // 4
    std::cout << "min top: " << min_heap.top() << "\n"; // 1
    return 0;
}
```

> 提示：`std::less` 让较大的元素“优先级更高”从而上浮到堆顶（大顶堆）；`std::greater` 则让较小的元素上浮到堆顶（小顶堆），这与 `std::sort` 中 `less` 升序、`greater` 降序的直观顺序相反。

---

## 6. `std::deque` 详解与选型原因

`std::deque`（Double-Ended Queue，**双端队列**，头文件 `<deque>`）是 C++ STL 中的序列式容器，支持在**头部和尾部以 $O(1)$ 时间复杂度增删**，同时支持 `[]` 随机访问。

### 6.1 底层结构：中控数组 + 分段连续缓冲区

与 `std::vector`（整块连续）和 `std::list`（离散节点）不同，`std::deque` 采用**假想连续、物理分段连续**的存储方式（以经典 SGI STL / `libstdc++` 实现为例）：

- **缓冲区（Buffer / Chunk）**：多个固定大小的连续小数组，用于实际存放元素。
- **中控数组（`map`）**：一个存放指针的动态数组，每个槽位指向一段缓冲区；初始分配的缓冲区指针通常放在 `map` 的**中间位置**，方便向前后双向扩展。

```text
中控数组 map（指针数组，T**）
         ... [ nullptr | ptr0 | ptr1 | ptr2 | nullptr ] ...
                           |      |      |
                           v      v      v
缓冲区 0（从后往前填）:  [ _ ,  _ , 10, 20 ]   <-- start 指向 10
缓冲区 1（填满）:        [ 30, 40, 50, 60 ]
缓冲区 2（从前往后填）:  [ 70, 80,  _ ,  _ ]   <-- finish 指向 80 后一格
```

### 6.2 迭代器设计

由于分段内存跨段时不能只靠 `++ptr` 前进，`deque` 的迭代器在经典实现中封装了 **4 个指针**，并用 `start`、`finish` 两个迭代器标定整个区间 `[start, finish)`：

- `cur`：当前指向的数据元素。
- `first`：当前所在缓冲区的起始地址。
- `last`：当前所在缓冲区的末尾哨兵。
- `node`：指向中控数组 `map` 中保存当前缓冲区地址的槽位（`T**`）。

当 `++it` 使 `cur == last` 时，通过 `++node` 跳到下一段缓冲区的 `first`；`--it` 遇到 `cur == first` 时，通过 `--node` 跳到前一段缓冲区的 `last - 1`。

### 6.3 头尾操作、扩容与随机访问

- **头插 / 尾插（$O(1)$）**：当前端/尾端缓冲区还有空位时直接构造；填满后只需新申请一段缓冲区挂到 `map` 前端或后端，无需搬移已有元素。
- **头删 / 尾删（$O(1)$）**：移动 `start` 或 `finish` 并析构元素，整段缓冲区为空时才释放。
- **中控数组扩容**：`map` 槽位用尽时，只需重新分配更大的**指针数组**并拷贝各段指针（不搬移任何实际数据元素），扩容代价远低于 `std::vector`。
- **随机访问 `dq[i]`**：理论上为 $O(1)$，但需要“计算相对 `start` 的总偏移量 → 定位第几段与段内偏移 → 两次寻址”，实际速度慢于 `std::vector`。

### 6.4 为什么 `stack` 和 `queue` 默认选用 `std::deque`？

| 维度 | `std::vector` | `std::deque` | `std::list` |
| --- | --- | --- | --- |
| 头插 / 头删 | $O(N)$ | **$O(1)$** | **$O(1)$** |
| 尾插 / 尾删 | 均摊 $O(1)$ | **$O(1)$** | **$O(1)$** |
| 中间插入 / 删除 | $O(N)$ | $O(N)$ | **$O(1)$**（给定位置） |
| 随机访问 `[]` | **$O(1)$（最快）** | $O(1)$（较慢） | 不支持 |
| 扩容代价 | 较高（搬移全部元素） | **极低（只扩中控指针数组）** | 无扩容 |
| CPU 缓存友好度 | **最高** | 较高（段内连续） | 较差（节点分散） |

1. **对比 `std::vector`**：
   - `vector` 扩容时存在整块拷贝/移动开销；`deque` 只需新增一段缓冲区并更新中控数组。
   - `queue` 需要头删（`pop_front`），`vector` 头部删除时间复杂度为 $O(N)$（且标准库 `vector` 未提供 `pop_front`），而 `deque` 为 $O(1)$。
2. **对比 `std::list`**：
   - `list` 每次插入都要单独动态分配节点，指针开销大、内存不连续，CPU 缓存局部性较差；`deque` 缓冲区内部连续，缓存命中率更高、内存碎片更少。
3. **扬长避短**：
   - `deque` 的短板在于中间位置插入/删除较慢（$O(N)$）、随机访问不如 `vector` 快，但 `stack` 和 `queue` 只访问两端且不提供随机访问，正好完全避开了这些短板。

### 6.5 局限性与迭代器失效

- **中间插入 / 删除较慢**：需要向较短一端成片移动元素（$O(N)$），且会导致所有迭代器、指针和引用失效。
- **头尾插入**：会使所有迭代器失效，但不会使指向已有元素的指针和引用失效。
- **高频遍历与排序场景**：通常建议直接使用 `std::vector`（或将数据拷贝到 `vector` 后再排序）。

---

## 7. 容器适配器模拟实现参考

利用模板的默认参数 `Container = std::deque<T>`，可以直观理解容器适配器如何将底层容器包装成 `stack` 和 `queue`：

```cpp
#include <cstddef>
#include <deque>

namespace my_stl
{
    template <class T, class Container = std::deque<T>>
    class stack
    {
    public:
        void push(const T& x)    { _con.push_back(x); }
        void pop()               { _con.pop_back(); }
        T& top()                 { return _con.back(); }
        const T& top() const     { return _con.back(); }
        bool empty() const       { return _con.empty(); }
        std::size_t size() const { return _con.size(); }

    private:
        Container _con;
    };

    template <class T, class Container = std::deque<T>>
    class queue
    {
    public:
        void push(const T& x)    { _con.push_back(x); }
        void pop()               { _con.pop_front(); }
        T& front()               { return _con.front(); }
        const T& front() const   { return _con.front(); }
        T& back()                { return _con.back(); }
        const T& back() const    { return _con.back(); }
        bool empty() const       { return _con.empty(); }
        std::size_t size() const { return _con.size(); }

    private:
        Container _con;
    };
}
```

---

## 8. 使用注意事项

- **空容器访问属于未定义行为（UB）**：在调用 `top()`、`front()`、`back()` 或 `pop()` 之前，务必先检查 `!empty()`。
- **`pop()` 不返回元素**：如果需要取出并删除栈顶/队头元素，必须先用 `top()` / `front()` 读取（或拷贝），再调用 `pop()`。
- **自定义类型放入 `priority_queue`**：若使用默认的 `std::less<T>` 或 `std::greater<T>`，元素类型需支持对应的 `<` 或 `>` 比较；或者传入自定义的仿函数 / Lambda 比较器。
