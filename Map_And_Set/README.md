# C++ STL 容器核心知识点笔记（序列式容器、关联式容器与 `map` / `set`）

## 目录

- [一、序列式容器 vs 关联式容器](#一序列式容器-vs-关联式容器)
  - [1. 本质区别](#1-本质区别)
  - [2. 序列式容器（Sequence Containers）](#2-序列式容器sequence-containers)
  - [3. 关联式容器（Associative Containers）](#3-关联式容器associative-containers)
  - [4. 容器适配器（Container Adapters）](#4-容器适配器container-adapters)
  - [5. 全维度对比与选型口诀](#5-全维度对比与选型口诀)
- [二、`set` 系列知识点（`std::set` / `std::multiset`）](#二set-系列知识点stdset--stdmultiset)
  - [1. 类声明与底层特性](#1-类声明与底层特性)
  - [2. 构造方式与迭代器](#2-构造方式与迭代器)
  - [3. 增删查核心接口与要点](#3-增删查核心接口与要点)
  - [4. `multiset` 与 `set` 的差异](#4-multiset-与-set-的差异)
- [三、`std::map` 与通用高级特性](#三stdmap-与通用高级特性)
  - [1. 基本概念与底层原理](#1-基本概念与底层原理)
  - [2. 常用操作与注意事项](#2-常用操作与注意事项)
  - [3. 迭代器特性与失效规则](#3-迭代器特性与失效规则)
  - [4. 自定义排序与严格弱序](#4-自定义排序与严格弱序)
  - [5. 高频坑点与 C++17/20 实用技巧](#5-高频坑点与-c1720-实用技巧)

---

## 一、序列式容器 vs 关联式容器

### 1. 本质区别

- **序列式容器**：逻辑结构为**线性序列**，两个位置存储的值之间没有紧密的关联关系（例如交换两个元素的位置，它依然是序列式容器）。元素按在容器中的**存储位置**顺序保存和访问。
- **关联式容器**：逻辑结构通常为**非线性结构**，元素之间有紧密的关联关系（例如交换两个位置的值，底层存储结构就会被破坏）。元素按**关键字（Key）**来保存和访问，核心目的是高效查找：
  - `set` 系列：**Key** 搜索场景的结构（只存关键字）。
  - `map` 系列：**Key / Value** 搜索场景的结构（存储键值对）。

---

### 2. 序列式容器（Sequence Containers）

| 容器 | 头文件 | 底层结构 | 内存连续性 | 随机访问 `[]` | 头部增删 | 尾部增删 | 中间增删 | 迭代器类型 |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `std::array` | `<array>` | 静态定长数组 | 连续 | `O(1)` | 不支持 | 不支持 | 不支持 | 随机访问 |
| `std::vector` | `<vector>` | 动态数组 | 连续 | `O(1)` | `O(n)` | 均摊 `O(1)` | `O(n)` | 随机访问 |
| `std::deque` | `<deque>` | 分段连续数组 | 分段连续 | `O(1)` | `O(1)` | `O(1)` | `O(n)` | 随机访问 |
| `std::list` | `<list>` | 双向循环链表 | 不连续 | 不支持 | `O(1)` | `O(1)` | `O(1)`（已知位置） | 双向 |
| `std::forward_list` | `<forward_list>` | 单向链表 | 不连续 | 不支持 | `O(1)` | 不支持 | `O(1)`（已知前驱） | 前向 |

#### 核心特点与注意点

1. **`std::array`（C++11）**
   - 大小在**编译期固定**，通常存放在栈上或内联存储，无堆内存分配开销。
   - 相比原生数组不会退化为指针，支持 `.size()`、`at()` 越界检查及标准库算法。
2. **`std::vector`（最常用）**
   - 内存完全连续，CPU 缓存命中率最高。
   - 容量不足时会触发扩容并迁移元素，**扩容会导致所有已有迭代器、指针、引用失效**。
   - 已知大概规模时可提前调用 `reserve(n)` 减少扩容拷贝。
3. **`std::deque`（双端队列）**
   - 由多段固定大小的连续内存块组成，通过中控指针数组统一管理。
   - 同时支持 `O(1)` 头尾增删和 `O(1)` 下标随机访问，但缓存局部性和遍历效率略逊于 `vector`。
4. **`std::list` 与 `std::forward_list`**
   - 节点独立分配，内存不连续，指针域空间开销较大。
   - 已知迭代器位置时，任意位置插入/删除均为 `O(1)`，且除被删元素外**不会使其他迭代器失效**。
   - `forward_list` 为极致省空间不提供 `.size()`，只提供 `insert_after` / `erase_after`。

---

### 3. 关联式容器（Associative Containers）

#### （1）有序关联式容器（底层：红黑树）
包含 `std::set`、`std::multiset`、`std::map`、`std::multimap`。

- **底层结构**：自平衡二叉搜索树（红黑树）。
- **核心特性**：
  - 按 `Key` 自动排序（默认升序 `std::less<Key>`）。
  - 增、删、查时间复杂度稳定为 `O(log n)`。
  - 支持范围查询（`lower_bound`、`upper_bound`）与有序遍历。
  - 迭代器为双向迭代器；插入不失效，删除仅被删元素迭代器失效。

#### （2）无序关联式容器（C++11，底层：哈希表）
包含 `std::unordered_set`、`std::unordered_multiset`、`std::unordered_map`、`std::unordered_multimap`。

- **底层结构**：哈希表（通常为链地址法：桶数组 + 链表）。
- **核心特性**：
  - 元素无序存放，位置由哈希函数 `std::hash<Key>` 与桶数量决定。
  - 增、删、查平均时间复杂度为 `O(1)`；严重哈希冲突下最坏退化为 `O(n)`。
  - 负载因子超过阈值时触发 `rehash` 重建桶，此时**所有迭代器失效**（指针和引用通常不失效）。
  - `Key` 需支持哈希计算（`std::hash`）与相等比较（`operator==`）。

---

### 4. 容器适配器（Container Adapters）

`stack`、`queue`、`priority_queue` 不是独立容器，而是基于序列式容器封装出来的接口受限适配器（**不提供迭代器**）：

- **`std::stack`**：默认底层为 `std::deque`（可选 `vector`、`list`），仅支持栈顶进出（LIFO）。
- **`std::queue`**：默认底层为 `std::deque`（可选 `list`），仅支持队尾入、队头出（FIFO）。
- **`std::priority_queue`**：默认底层为 `std::vector`，基于堆操作维护极值，插入和弹出堆顶为 `O(log n)`，访问堆顶为 `O(1)`。

---

### 5. 全维度对比与选型口诀

| 对比维度 | 序列式容器 | 有序关联式容器 | 无序关联式容器 |
| :--- | :--- | :--- | :--- |
| **典型代表** | `vector`, `deque`, `list`, `array` | `set`, `map`, `multiset`, `multimap` | `unordered_set`, `unordered_map` |
| **存储核心** | 线性位置 | `Key` 的偏序关系 | `Key` 的哈希映射 |
| **元素查找** | 线性 `O(n)`（有序后可二分） | 红黑树 `O(log n)` | 哈希表 平均 `O(1)` |
| **是否有序** | 保持线性顺序 | 始终按 `Key` 有序 | 无序 |
| **修改元素** | 非 `const` 均可直接修改 | `set` 元素与 `map` 的 `Key` 不可改 | `unordered_set` 元素与 `map` 的 `Key` 不可改 |
| **内存开销** | `array`/`vector` 极低，`list` 较高 | 每节点存父/左/右指针及颜色，较高 | 桶数组 + 节点指针，较高 |

**实战选型口诀**：
1. 绝大多数线性场景优先 `std::vector`（连续内存缓存友好）。
2. 长度编译期固定且避免堆分配：用 `std::array`。
3. 频繁在首尾两端增删：用 `std::deque`。
4. 频繁在中间已知位置增删且要求迭代器长期不失效：用 `std::list`。
5. 按 `Key` 快速查找 / 去重 / 计数：
   - 不要求有序、不涉及范围查询 → `unordered_map` / `unordered_set`。
   - 需要有序遍历、前驱后继或防止哈希被卡退化 → `map` / `set`。
   - 静态数据批量构建后只查不改 → 可考虑 `std::vector` + `std::sort` + `std::lower_bound`（注意：不会自动去重，去重需配合 `std::unique` + `erase`；判断存在需检查 `it != v.end() && *it == key` 或用 `std::binary_search`，计数可用 `upper_bound - lower_bound`）。

---

## 二、`set` 系列知识点（`std::set` / `std::multiset`）

### 1. 类声明与底层特性

```cpp
template < class T,                        // set::key_type / value_type
           class Compare = less<T>,        // set::key_compare / value_compare
           class Alloc = allocator<T>      // set::allocator_type
         > class set;
```

- **模板参数说明**：
  - `T`：`set` 底层关键字的类型（`key_type` 与 `value_type` 均为 `T`）。
  - `Compare`：比较仿函数，默认是 `std::less<T>`（要求 `T` 支持 `<` 比较，默认升序）；若不支持或需要自定义排序（如 `std::greater<T>` 降序），可自行传入仿函数作为第二个模板参数。
  - `Alloc`：空间配置器，默认从 `std::allocator<T>` 申请节点内存；如需自定义内存池可传第三个模板参数。**一般情况下后两个模板参数都无需显式传递。**
- **底层实现与特性**：底层为红黑树（平衡二叉搜索树），增删查效率均为 `O(log N)`；迭代器遍历走搜索树的中序遍历，因此结果天然有序（且 `set` 自动去重）。

---

### 2. 构造方式与迭代器

#### （1）常用构造函数

```cpp
// 1. 无参默认构造
explicit set(const key_compare& comp = key_compare(),
             const allocator_type& alloc = allocator_type());

// 2. 迭代器区间构造
template <class InputIterator>
set(InputIterator first, InputIterator last,
    const key_compare& comp = key_compare(),
    const allocator_type& = allocator_type());

// 3. 拷贝构造
set(const set& x);

// 4. initializer_list 列表构造
set(initializer_list<value_type> il,
    const key_compare& comp = key_compare(),
    const allocator_type& alloc = allocator_type());
```

#### （2）迭代器特性

```cpp
// iterator -> a bidirectional iterator to const value_type
iterator begin();
iterator end();
reverse_iterator rbegin();
reverse_iterator rend();
```

- 支持正向（`begin()`/`end()`）和反向（`rbegin()`/`rend()`）遍历，支持范围 `for`。
- 迭代器为**双向迭代器**（支持 `++`、`--`）。
- **不可通过迭代器修改元素**：`set` 的 `iterator` 和 `const_iterator` 均指向常量关键字，直接修改（如 `*it = 1`）会破坏底层搜索树结构，编译期会报错。

---

### 3. 增删查核心接口与要点

```cpp
// Member types
// key_type   -> T
// value_type -> T

// 1. 插入
pair<iterator, bool> insert(const value_type& val);          // 单个插入，已存在则失败（second 为 false）
void insert(initializer_list<value_type> il);                // 列表插入，已存在的值不会插入
template <class InputIterator>
void insert(InputIterator first, InputIterator last);        // 区间插入，已存在的值不会插入

// 2. 查找与统计
iterator find(const value_type& val);                        // 找到返回对应迭代器，否则返回 end()
size_type count(const value_type& val) const;                // 返回 val 的个数（set 中为 0 或 1）

// 3. 删除
iterator erase(const_iterator position);                     // 删除指定迭代器位置的元素，返回下一个迭代器
size_type erase(const value_type& val);                      // 删除 val，不存在返回 0，存在返回 1
iterator erase(const_iterator first, const_iterator last);   // 删除 [first, last) 区间元素

// 4. 边界二分查找
iterator lower_bound(const value_type& val) const;           // 返回第一个 >= val 位置的迭代器
iterator upper_bound(const value_type& val) const;           // 返回第一个 > val 位置的迭代器
```

- **查找效率区别**：算法库 `std::find(s.begin(), s.end(), x)` 是线性查找 `O(N)`；成员函数 `s.find(x)` 利用红黑树查找，效率为 `O(log N)`，应优先使用。
- **存在性判断**：可通过 `s.find(x) != s.end()`、`s.count(x)` 或 C++20 的 `s.contains(x)` 判断元素是否存在。
- **排序规则**：`set<string>` 按字典序（ASCII 码大小）排序；如需降序可使用 `set<T, greater<T>>`。
- **区间删除**：删除闭区间 `[a, b]` 时，用 `lower_bound(a)` 定位起点（`>= a`）、`upper_bound(b)` 定位终点（`> b`），再调用 `erase(itlow, itup)` 删除左闭右开区间 `[itlow, itup)`。

---

### 4. `multiset` 与 `set` 的差异

`std::multiset` 与 `std::set` 同在 `<set>` 头文件中，核心区别在于 **`multiset` 支持值冗余（排序但不去重）**：

| 操作 | `std::set` | `std::multiset` |
| :--- | :--- | :--- |
| **去重性** | 排序 + 去重 | 仅排序，不去重 |
| **`insert(val)` 返回值** | `pair<iterator, bool>` | `iterator`（直接插入，不会因重复失败） |
| **`find(x)` 行为** | 返回唯一匹配元素或 `end()` | 若有多个 `x`，返回**中序遍历的第一个** `x` |
| **`count(x)` 行为** | 返回 `0` 或 `1` | 返回 `x` 的**实际个数** |
| **`erase(x)` 行为** | 删除唯一的 `x`（返回 `0` 或 `1`） | 删除**所有的 `x`**（返回删除个数） |

- **遍历所有相等元素**：先用 `pos = ms.find(x)` 定位中序第一个 `x`，再配合 `while (pos != ms.end() && *pos == x)` 向后遍历。
- **只删一个重复元素**：直接调用 `ms.erase(x)` 会删掉全部的 `x`；只删单个时应先 `find(x)` 再 `erase(pos)`。

---

## 三、`std::map` 与通用高级特性

### 1. 基本概念与底层原理

| 容器 | 头文件 | 存储元素类型 | Key 是否可重复 | 底层实现 | 增删查复杂度 |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `std::set` | `<set>` | `Key` | 否 | 红黑树 | `O(log n)` |
| `std::multiset` | `<set>` | `Key` | 是 | 红黑树 | `O(log n)` |
| `std::map` | `<map>` | `std::pair<const Key, T>` | 否 | 红黑树 | `O(log n)` |
| `std::multimap` | `<map>` | `std::pair<const Key, T>` | 是 | 红黑树 | `O(log n)` |

- **有序性**：中序遍历即得到按 `Key` 有序的结果。
- **等价判重**：`set` 和 `map` 不使用 `==` 判重，而是通过比较器判断等价性：当 `!(a < b) && !(b < a)` 为真时，认为 `a` 与 `b` 等价（重复）。
- **Key 不可修改**：`set` 的元素及 `map` 的 `first`（即 `const Key`）不可通过迭代器直接修改，否则会破坏红黑树结构；`map` 只能修改 `second`（Value）。

---

### 2. 常用操作与注意事项

#### （1）插入操作

```cpp
#include <map>
#include <string>

std::map<std::string, int> mp;

// 1. insert：返回 pair<iterator, bool>
// 若 key 已存在，insert 不会覆盖原有值，返回 {已有元素迭代器, false}
auto [it, ok] = mp.insert({"apple", 1});

// 2. emplace：原地构造，减少临时对象拷贝
mp.emplace("banana", 2);

// 3. operator[]：若 key 不存在会默认构造并插入；若存在则覆盖
mp["apple"] = 10;

// 4. C++17 新增：try_emplace 与 insert_or_assign
mp.try_emplace("pear", 3);        // key 不存在时才构造并插入，避免无效构造开销
mp.insert_or_assign("apple", 20); // 不存在则插入，存在则覆盖（不要求 Value 可默认构造）
```

- **注意**：`std::multimap` 没有 `operator[]` 和 `at()`，因为同一 `Key` 可对应多个 `Value`。

#### （2）查找与范围查询

- `find(key)`：返回指向目标元素的迭代器；未找到返回 `end()`。
- `count(key)`：`set`/`map` 返回 `0` 或 `1`；`multiset`/`multimap` 返回匹配元素的个数。
- `contains(key)`（C++20）：直接返回 `bool`，用于判断是否存在更直观。
- `at(key)`（仅 `map`）：访问指定 `Key` 对应的 `Value`，若不存在则抛出 `std::out_of_range` 异常（不会隐式插入）。
- **二分范围查找**：
  - `lower_bound(key)`：返回第一个 `>= key` 的元素迭代器。
  - `upper_bound(key)`：返回第一个 `> key` 的元素迭代器。
  - `equal_range(key)`：返回 `pair<iterator, iterator>`，表示等于 `key` 的半开区间 `[lower_bound, upper_bound)`。

#### （3）删除操作

- `erase(key)`：删除所有等于 `key` 的元素，返回删除数量（在 `multiset`/`multimap` 中会删掉**全部**匹配项）。
- `erase(it)`：删除指定位置元素，返回**下一个有效迭代器**。

```cpp
// multiset / multimap 只删除单个匹配元素：
if (auto it = ms.find(x); it != ms.end()) {
    ms.erase(it);
}

// 遍历过程中安全删除（C++11 起）：
for (auto it = mp.begin(); it != mp.end(); ) {
    if (it->second == 0) {
        it = mp.erase(it); // 必须接收返回的新迭代器
    } else {
        ++it;
    }
}
```

---

### 3. 迭代器特性与失效规则

- **双向迭代器**：仅支持 `++it`、`--it`，**不支持**随机算术运算（如 `it + 2`、`it1 < it2`）。
- **失效规则**：
  - **插入元素**：不会使任何已有的迭代器、指针或引用失效。
  - **删除元素**：仅使指向**被删除元素**的迭代器、指针和引用失效，其余元素的均保持有效。

---

### 4. 自定义排序与严格弱序

默认比较器为 `std::less<Key>`（升序）。常见自定义排序方式如下：

```cpp
#include <functional>
#include <set>

// 1. 使用标准库仿函数降序排列
std::set<int, std::greater<int>> desc_set;

// 2. 自定义类型重载 operator<
struct Node {
    int id;
    int score;

    bool operator<(const Node& other) const {
        if (score != other.score) {
            return score > other.score; // 按分数降序
        }
        return id < other.id; // 分数相同时按 id 升序，防止被误判为重复元素
    }
};
std::set<Node> node_set;

// 3. 独立比较器仿函数
struct NodeCmp {
    bool operator()(const Node& a, const Node& b) const {
        if (a.score != b.score) {
            return a.score > b.score;
        }
        return a.id < b.id;
    }
};
std::set<Node, NodeCmp> custom_set;
```

- **严格弱序（Strict Weak Ordering）硬性约束**：
  1. **非自反性**：`cmp(x, x)` 必须为 `false`（**绝对不能写成 `<=` 或 `>=`**，否则会引发未定义行为甚至崩溃）。
  2. **非对称性**：若 `cmp(a, b)` 为 `true`，则 `cmp(b, a)` 必须为 `false`。
  3. **传递性**：若 `cmp(a, b)` 且 `cmp(b, c)` 为 `true`，则 `cmp(a, c)` 必须为 `true`；等价关系也须满足传递性。

---

### 5. 高频坑点与 C++17/20 实用技巧

1. **`map[key]` 的隐式插入副作用**
   在只读查询中写 `if (mp[k] == 0)` 会将不存在的 `k` 自动插入 `map`（值为默认构造的 `0`），污染 `size()` 与遍历结果。只读判断请使用 `mp.contains(k)`（C++20）或 `mp.find(k) != mp.end()`。
2. **自定义比较器缺少次级关键字导致“吞元素”**
   若只按 `score` 比较两个不同的 `Node`，当两者 `score` 相同时，红黑树会判定它们等价而拒绝插入第二个元素。需用唯一标识字段（如 `id`）兜底比较。
3. **C++17 `extract` 零拷贝修改 `Key`**
   无需删除并重新分配内存，可直接摘下红黑树节点修改 `Key` 后插回：
   ```cpp
   auto node = mp.extract("old_key");
   if (!node.empty()) {
       node.key() = "new_key";
       mp.insert(std::move(node));
   }
   ```
4. **结构化绑定遍历推荐加 `const auto&`（C++17）**
   ```cpp
   for (const auto& [k, v] : mp) {
       // 避免每次迭代拷贝 pair<const Key, T>
   }
   ```
