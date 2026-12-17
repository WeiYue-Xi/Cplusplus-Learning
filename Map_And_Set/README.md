# map 与 set

想把一串水果名去重，用 `std::set`。想知道每种水果出现了几次，用 `std::map`。要保留同一名学生的多条选课记录，可以用 `std::multimap`。选容器时先想清楚两件事：**每个键要不要关联额外的数据？等价的键能不能重复出现？**

| 要存什么 | 每个键最多一条记录 | 同一个键允许多条记录 | 头文件 |
| --- | --- | --- | --- |
| 键 | `std::set<Key>` | `std::multiset<Key>` | `<set>` |
| 键和值 | `std::map<Key, T>` | `std::multimap<Key, T>` | `<map>` |

这四种容器都按比较器规定的顺序遍历。本文使用 **C++20**，较新接口标注了引入版本。

## 目录

| 基础用法 | 操作与边界 | 原理与选型 |
| --- | --- | --- |
| [一、容器分类](#一容器分类) | [五、下标运算符](#五下标运算符) | [九、接口复杂度](#九接口复杂度) |
| [二、pair 键值对](#二pair-键值对) | [六、迭代器与失效规则](#六迭代器与失效规则) | [十、搜索树与底层实现](#十搜索树与底层实现) |
| [三、set 与 multiset](#三set-与-multiset) | [七、比较器与严格弱序](#七比较器与严格弱序) | [十一、C++17 与 C++20 实用接口](#十一c17-与-c20-实用接口) |
| [四、map 与 multimap](#四map-与-multimap) | [八、范围查询与边界](#八范围查询与边界) | [十二、容器选型](#十二容器选型) |

## 一、容器分类

### 序列式容器

序列式容器按位置组织元素，顺序由构造、插入、删除、排序等操作决定。下面的增删复杂度按单个元素计算，底层结构列举常见实现。

| 容器 / 头文件 | 存储形式 | 下标访问 | 头部增删 | 尾部增删 | 中间增删 | 迭代器 |
| --- | --- | --- | --- | --- | --- | --- |
| `array` / `<array>` | 定长连续数组 | O(1) | 不支持 | 不支持 | 不支持 | 连续 |
| `vector` / `<vector>` | 动态连续数组 | O(1) | O(n) | 均摊 O(1) | O(n) | 连续 |
| `deque` / `<deque>` | 分段存储 | O(1) | O(1) | O(1) | O(n) | 随机访问 |
| `list` / `<list>` | 双向链表 | 不支持 | O(1) | O(1) | 已知位置 O(1) | 双向 |
| `forward_list` / `<forward_list>` | 单向链表 | 不支持 | O(1) | 无专用尾部接口 | 已知前驱 O(1) | 前向 |

- `std::array<T, N>` 的长度在编译期确定，元素随对象存储。支持 `size()` 和带越界检查的 `at()`，不会像原生数组那样隐式退化成指针。
- `vector` 通常具有良好的缓存局部性。`reserve(n)` 预留容量，`resize(n)` 改变元素个数。`vector<bool>` 是特化，不保证像普通 `vector<T>` 一样连续存放 `bool` 对象。
- `deque` 支持随机访问，但不能假设整个序列在内存中连续。
- 链表的 O(1) 指已经找到操作位置后的开销。按下标定位通常需要 O(n)。`forward_list` 没有 `size()`，常用 `before_begin()`、`insert_after()` 和 `erase_after()`。

### 有序与无序关联式容器

关联式容器按键组织数据。以查找某个学号为例，有序容器依据比较器定位，无序容器利用哈希值选择桶，再用相等谓词识别匹配项。

| 特性 | 有序关联式容器 | 无序关联式容器（C++11） |
| --- | --- | --- |
| 类型 | `set`、`multiset`、`map`、`multimap` | `unordered_set`、`unordered_multiset`、`unordered_map`、`unordered_multimap` |
| 头文件 | `<set>`、`<map>` | `<unordered_set>`、`<unordered_map>` |
| 常见实现 | 平衡搜索树，通常为红黑树 | 哈希表，常用桶数组和链表 |
| 键的等价性 | `!comp(a, b) && !comp(b, a)` | `key_equal(a, b)` 为真 |
| `find` | O(log n) | 平均 O(1)，最坏 O(n) |
| 遍历与范围 | 按比较器顺序，可查上下界 | 不保证按键排序，可查等价键组 |
| 迭代器 | 双向 | 至少前向 |

无序容器默认使用 `std::hash<Key>` 和 `std::equal_to<Key>`。自定义哈希和相等谓词时，**相等的键必须具有相同的哈希值**。不同的键可以产生相同的哈希值，这叫哈希冲突。

### 容器适配器

适配器限制了底层容器的访问方式，以下三种都不公开遍历用的 `begin()` / `end()`。

| 适配器 | 头文件 | 默认底层 | 访问方式 |
| --- | --- | --- | --- |
| `stack` | `<stack>` | `deque` | 后进先出，`top()` 读取栈顶 |
| `queue` | `<queue>` | `deque` | 先进先出，`front()` 读取队头 |
| `priority_queue` | `<queue>` | `vector` | 默认最大值优先，`top()` 取堆顶 |

`priority_queue` 读堆顶为 O(1)，插入和弹出需要 O(log n) 次堆比较。底层 `vector` 扩容时还会产生迁移开销。

## 二、pair 键值对

`std::pair<T1, T2>` 在 `<utility>` 中定义，用 `first` 和 `second` 访问两个成员。它既能表示一条记录，也能从函数一次返回两个结果。

```cpp
std::pair<std::string, int> fruit{"apple", 2};
auto other = std::make_pair(std::string{"pear"}, 3);
std::pair third{std::string{"plum"}, 1}; // C++17 类模板实参推导

fruit.second += 1;
const auto& [name, count] = fruit;       // C++17，引用原成员
// name == "apple"，count == 3
```

- `std::make_pair("pear", 3)` 推导出的第一个成员类型是 `const char*`。需要按文本内容比较时，显式使用 `std::string`。
- 两个 `pair` 按字典序比较，先比较 `first`，等价时才比较 `second`。例如 `std::pair{1, 9} < std::pair{2, 0}` 为真。
- `map<Key, T>` 的元素类型是 `std::pair<const Key, T>`。容器仅按键比较，值不参与判重。`first` 只读，非 `const map` 的 `second` 可以修改。

同样写作 `auto [it, ok] = m.insert(...)` 时，拆开的是**插入结果**。`it` 指向容器中的记录，`ok` 表示这次是否真的插入。使用 `it->first` 和 `it->second` 才能读到记录的键和值。

## 三、set 与 multiset

### 模板参数与构造

下面是简化的模板声明，仅用于说明类型和默认参数。

```cpp
template<class Key,
         class Compare = std::less<Key>,
         class Allocator = std::allocator<Key>>
class set;
```

`Key` 同时是 `key_type` 和 `value_type`。`Compare` 决定遍历顺序与键的等价性，默认按 `std::less<Key>` 排序。`Allocator` 负责内存分配，通常保留默认值。`multiset` 的模板参数相同。

```cpp
std::set<int> empty;
std::set<int> s{4, 1, 4, 2};                   // 1 2 4
std::vector<int> data{5, 2, 5};
std::set<int> from_range(data.begin(), data.end()); // 2 5
std::set<int> copy(s);
std::set<int, std::greater<int>> desc{4, 1, 2}; // 4 2 1
```

`std::set<std::string>` 默认按字符串的字符序列作字典序比较。中文按拼音排序、忽略大小写等需求需要额外的比较规则。

### 插入、查找与删除

```cpp
std::set<int> s{1, 2, 4};
auto [it, inserted] = s.insert(2);   // *it == 2，inserted == false
s.insert({3, 4, 5});                 // 1 2 3 4 5
if (auto pos = s.find(4); pos != s.end())
    s.erase(pos);                    // 删除位置 pos，返回后继
auto removed = s.erase(9);           // removed == 0
bool exists = s.contains(3);         // C++20，true
```

| 操作 | `set` | `multiset` |
| --- | --- | --- |
| 单值 `insert(x)` | 返回 `pair<iterator, bool>` | 返回新元素的迭代器 |
| `find(x)` | 唯一匹配项或 `end()` | 任一等价项或 `end()`，不保证第一个 |
| `count(x)` | 0 或 1 | 等价项总数 |
| `erase(x)` | 删除 0 或 1 项 | 删除所有等价项 |
| `erase(it)` | 删除指定一项 | 删除指定一项 |

**遍历全部重复项**用 `equal_range`，只删一个时先查找并确认迭代器有效。

```cpp
std::multiset<int> ms{1, 3, 3, 3, 5};
auto [first, last] = ms.equal_range(3);
for (auto it = first; it != last; ++it)
    std::cout << *it << ' ';         // 3 3 3

if (first != last)
    ms.erase(first);                 // 还剩两个 3
auto n = ms.erase(3);                // n == 2
```

## 四、map 与 multimap

### 模板参数与常用类型

```cpp
template<class Key, class T,
         class Compare = std::less<Key>,
         class Allocator = std::allocator<std::pair<const Key, T>>>
class map;
```

以 `std::map<std::string, int>` 为例，`key_type` 是 `std::string`，`mapped_type` 是 `int`，`value_type` 是 `std::pair<const std::string, int>`。`Compare` 只比较键，`Allocator` 的分配对象类型与元素类型对应。

### 插入时，已有的值会怎样？

```cpp
std::map<std::string, int> m;
auto [it, ok] = m.insert({"apple", 1}); // ok == true
m.emplace("apple", 2);                  // 仍为 1
m.try_emplace("apple", 3);              // 仍为 1
m.insert_or_assign("apple", 4);         // 更新为 4
m["apple"] += 1;                        // 更新为 5
```

| 写法 | 键不存在 | 键已存在 |
| --- | --- | --- |
| `insert({k, v})` | 插入键值对 | 保留原值 |
| `emplace(k, args...)` | 原地构造元素 | 保留原值，可能先构造再销毁候选元素 |
| `try_emplace(k, args...)`（C++17） | 用参数构造映射值 | 保留原值，不用这些参数构造映射值 |
| `insert_or_assign(k, v)`（C++17） | 直接插入 | 赋值给已有元素，返回结果的 `second` 为 `false` |
| `m[k] = v` | 先创建映射值，再赋值 | 赋值给已有元素 |

`try_emplace` 无法阻止调用前的参数求值。例如 `m.try_emplace(k, expensive())` 仍会执行 `expensive()`。如果映射值的构造函数很贵，可以直接传构造参数，让容器在需要时构造。

### multimap 的一对多查询

一个学生可以选多门课程。`multimap` 允许同一学号对应多条记录，因此没有 `operator[]` 和 `at()`。对于下面这样依次调用的无提示 `emplace`，等价键组中的记录按插入顺序出现。

```cpp
std::multimap<int, std::string> courses;
courses.emplace(101, "C++");
courses.emplace(102, "Math");
courses.emplace(101, "Algorithms");

auto [first, last] = courses.equal_range(101);
for (auto it = first; it != last; ++it)
    std::cout << it->second << '\n'; // C++、Algorithms 各占一行
```

想退掉指定的一门课，先在 `[first, last)` 中找课名，再执行 `erase(it)`。直接调用 `erase(101)` 会删掉该学生的所有选课。

## 五、下标运算符

### `map::operator[]` 返回什么？

对 `std::map<Key, T>`，**`m[k]` 返回映射值的左值引用 `T&`**，它绑定到容器内键值对的 `second` 成员。两个重载的返回类型相同。

```cpp
mapped_type& operator[](const key_type& k); // 左值键
mapped_type& operator[](key_type&& k);      // 右值键，C++11
```

`key_type` 是 `Key`，`mapped_type` 是 `T`。查找已有键时，`m[k]` 直接引用原值。键缺失时，容器先插入一条记录，再返回新值的引用。使用默认分配器时，新值按值初始化，例如 `int` 得到 0，`std::string` 得到空串。

```cpp
std::map<std::string, int> counts;
++counts["pear"];  // 缺少该键，先插入 {"pear", 0}，再递增到 1
++counts["pear"];  // 引用已有的 int，递增到 2
int n = counts["apple"]; // n == 0，此时 counts.size() == 2
```

### 从 `insert` 的返回值推导 `operator[]`

用普通单元素 `insert` 模拟左值键重载，可以看出返回的引用来自哪里。

```cpp
mapped_type& operator[](const key_type& k)
{
    return (*((this->insert(std::make_pair(k, mapped_type()))).first)).second;
}
```

把上面的 `return` 逐步展开，注意区分**插入结果**和**容器中的元素**这两层 `pair`。

```cpp
std::pair<iterator, bool> ret = this->insert(std::make_pair(k, mapped_type()));
iterator it = ret.first;
std::pair<const key_type, mapped_type>& entry = *it;
return entry.second;
```

| 表达式 | 在 `std::map<std::string, int>` 中的含义 |
| --- | --- |
| `std::make_pair(k, mapped_type())` | 构造待插入的键值对，例如 `{"pear", 0}` |
| `ret.first` | 指向新插入记录或已有记录的迭代器 |
| `ret.second` | 是否插入了新记录，类型为 `bool` |
| `*it` | 访问容器中的 `std::pair<const std::string, int>` |
| `(*it).second` | 访问记录中存储计数的那个 `int`，等价于 `it->second` |

当 `"pear"` 已经对应 2 时，插入 `{"pear", 0}` 会得到 `ret.second == false`，而 `ret.first` 仍指向 `{"pear", 2}`。因此两种插入结果都可以直接写成 `return ret.first->second;`。

### 为什么函数返回后还能修改原值？

在常见的红黑树实现中，节点保存键值对。局部变量 `ret` 和 `it` 在函数结束时销毁，节点仍由 `map` 持有。`entry` 通过 `&` 引用节点内的键值对，函数又以 `mapped_type&` 返回它的 `second`。如果把 `entry` 写成 `auto entry = *it;`，就会复制一份键值对，返回其成员的引用会产生悬空引用。

```cpp
std::map<std::string, int> scores{{"apple", 10}};
auto copy = scores["apple"];  // int，保存当前值 10
auto& ref = scores["apple"];  // int&，绑定到记录的 second
ref = 20;
scores["apple"] += 5;
// copy == 10，ref == 25，scores.at("apple") == 25
```

插入其他键时，`ref` 保持有效。删除 `"apple"` 这条记录或销毁 `scores` 后，`ref` 失效。

### C++17 起的等价写法

`insert` 模拟版每次调用都会先构造 `mapped_type()`。C++17 起，左值键重载的行为等价于下面的写法，`try_emplace` 只在键缺失时构造映射值。

```cpp
mapped_type& operator[](const key_type& k)
{
    return this->try_emplace(k).first->second;
}
```

因为 `[]` 可能插入，所以 `const map` 不能用它。使用默认分配器且 `T` 没有默认构造函数时，即使运行时键一定存在，`m[k]` 也可能无法编译。可改用 `at` 访问、`try_emplace` 构造或 `insert_or_assign` 写入。

### 只读查询怎么选？

| 目的 | 写法 | 键不存在时 |
| --- | --- | --- |
| 只判断存在 | `m.contains(k)`（C++20） | `false` |
| 找到后读取值 | `auto it = m.find(k)` | 返回 `m.end()` |
| 要求键必须存在 | `m.at(k)` | 抛出 `std::out_of_range` |
| 统计记录数 | `m.count(k)` | 0 |

要区分“键不存在”和“值恰好是 0”，可以只查一次：

```cpp
if (auto it = counts.find("plum"); it != counts.end() && it->second == 0) {
    // 只有已存在且值为 0 时才进入
}
```

## 六、迭代器与失效规则

四种有序关联式容器的迭代器均支持双向移动。`begin()` 指向第一项，`end()` 指向尾后位置。逆序遍历使用 `rbegin()` 和 `rend()`。

- 可以使用 `++it`、`--it`，不支持 `it + 2`、`it1 - it2` 或 `it1 < it2`。`std::next(it, k)` 走 k 步需要 O(k)，移动范围必须有效。
- 空容器的 `begin() == end()`。不能解引用 `end()` 或对 `begin()` 执行递减。非空时可用 `std::prev(s.end())` 访问末项。
- `set` 和 `multiset` 通过迭代器提供只读键。遍历非只读的 `map` / `multimap` 时，`auto& [k, v]` 可以修改 `v`，`const auto& [k, v]` 适合只读，`auto [k, v]` 会复制记录。

| 容器与操作 | 对已有迭代器、指针和引用的影响 |
| --- | --- |
| 有序关联容器插入 | 已有元素的迭代器、指针和引用均保持有效 |
| 有序关联容器删除 | 仅指向被删除元素的失效 |
| 无序关联容器发生 `rehash` | 所有迭代器失效，已有元素的指针和引用保持有效 |
| `vector` 重新分配存储 | 全部失效，包括旧的尾后迭代器 |
| `vector` 插入且未重新分配 | 插入点及之后的迭代器、指针和引用失效，旧 `end()` 也失效 |

**遍历中删除**时，让 `erase` 返回的迭代器接替原来的位置，保留元素时才递增。

```cpp
for (auto it = counts.begin(); it != counts.end(); ) {
    if (it->second == 0)
        it = counts.erase(it);
    else
        ++it;
}
```

`erase(it)` 的参数必须指向实际元素，不能传 `end()`。区间版本 `erase(first, last)` 允许 `last == end()`，也允许有效的空区间。

## 七、比较器与严格弱序

有序关联容器通过比较器 `comp` 判断键是否等价：

```cpp
bool equivalent = !comp(a, b) && !comp(b, a);
```

这个判断不要求 `a == b`。例如按十位分组，比较器写成 `a / 10 < b / 10`，正整数 11、12、13 就互相等价。`multiset` 对 12 调用 `equal_range` 能找到这三项，按 `*it == 12` 筛选只会得到一项。

### 排名时保留同分学生

```cpp
struct Student {
    int id;
    int score;
};

struct Rank {
    bool operator()(const Student& a, const Student& b) const {
        if (a.score != b.score)
            return a.score > b.score; // 分数高的排在前面
        return a.id < b.id;           // 同分按学号升序
    }
};

std::set<Student, Rank> students{{2, 95}, {3, 98}, {1, 95}};
// 遍历得到的学号依次为 3、1、2
```

只比较分数时，`set` 会把两名 95 分的学生视作等价键。加入学号后，分数和学号都相同才算重复。**同一学号、不同分数仍可同时存在**。如果业务要求一人只有一份成绩，可用 `map<学号, 分数>` 存储，再按需要排序展示。

### 如何检查比较器？

1. **非自反性**：`comp(x, x)` 必须为假。不要用 `<=` 或 `>=` 实现先后关系。
2. **非对称性**：若 `comp(a, b)` 为真，`comp(b, a)` 必须为假。
3. **传递性**：若 a 排在 b 前，b 排在 c 前，则 a 必须排在 c 前。
4. **等价关系的传递性**：若 a 与 b 等价，b 与 c 等价，则 a 与 c 等价。

可以为类型定义 `operator<` 来提供默认顺序，也可以传入独立的比较器。需要多种排序方式时，独立比较器便于复用。比较器依赖的外部状态不能改变容器中已有键的相对顺序。

## 八、范围查询与边界

### 上下界取决于比较器

设 `x` 是查询键，`e` 是容器中的某个键。以下操作均按**容器的遍历顺序**寻找第一个满足条件的位置，找不到时返回 `end()`。

| 成员函数 | 一般条件 | 升序 `std::less<>` | 降序 `std::greater<>` |
| --- | --- | --- | --- |
| `lower_bound(x)` | `!comp(e, x)` | 第一个 `e >= x` | 第一个 `e <= x` |
| `upper_bound(x)` | `comp(x, e)` | 第一个 `e > x` | 第一个 `e < x` |

非 `const` 容器的这两个成员函数返回 `iterator`，`const` 容器的重载返回 `const_iterator`。`equal_range(x)` 同时返回两个边界，形成左闭右开区间。

```text
升序，查询 3
元素        1     3     3     5     7     end
                  ↑           ↑
              lower_bound  upper_bound
                  └── 两个 3 ──┘
```

- 查询不存在的 4，两个边界都指向 5，匹配区间为空。
- 查询 9，两个边界都等于 `end()`。
- 降序序列 `{9, 7, 5}` 查询 7，`lower_bound` 指向 7，`upper_bound` 指向 5。

### 前驱、后继与区间删除

下面使用默认升序，前驱和后继分别表示**严格小于**与**严格大于**查询值的最近元素。

```cpp
std::multiset<int> s{1, 3, 3, 5, 7};
int x = 3;
auto lo = s.lower_bound(x);
auto hi = s.upper_bound(x);
if (lo != s.begin())
    std::cout << *std::prev(lo) << '\n'; // 1
if (hi != s.end())
    std::cout << *hi << '\n';            // 5

int a = 3, b = 5;
if (a <= b)
    s.erase(s.lower_bound(a), s.upper_bound(b)); // 删除 [3, 5]，剩下 1、7
```

删除数值闭区间 `[a, b]` 时必须保证迭代器区间有效。若使用降序排列且 `a <= b`，应写成 `s.erase(s.lower_bound(b), s.upper_bound(a))`。

### 成员函数和通用算法有什么区别？

| 写法 | 在有序 `set` 上的代价 | 匹配规则 |
| --- | --- | --- |
| `s.find(x)` | O(log n) | 使用容器的比较器判断等价 |
| `std::find(s.begin(), s.end(), x)` | O(n) | 使用 `==` |
| `s.lower_bound(x)` | O(log n) | 使用容器的比较器 |
| `std::lower_bound(s.begin(), s.end(), x, s.key_comp())` | O(log n) 次比较，最多 O(n) 次迭代器移动 | 显式传入相同的比较器 |

通用二分算法需要移动到区间中点，树的双向迭代器只能逐步移动。对 `set` / `map` 优先使用成员函数。对已排序的 `vector`，随机访问迭代器可以直接跳到中点，适合使用通用算法。

## 九、接口复杂度

下表适用于 `set`、`multiset`、`map`、`multimap`。`n` 表示当前元素数，`k` 表示等价项数或操作区间长度。假设一次键比较是常数开销，长字符串的比较还要考虑公共前缀长度。

| 操作 | 时间复杂度 | 说明 |
| --- | --- | --- |
| `size()`、`empty()`、`begin()`、`end()` | O(1) | 不需要遍历 |
| 普通单值 `insert`、`emplace` | O(log n) | 提示位置恰好是插入点的后继时，带提示插入可达均摊 O(1) |
| `find`、`contains`、`lower_bound`、`upper_bound` | O(log n) | `contains` 从 C++20 起可用 |
| `equal_range` | O(log n) | 仅定位边界，遍历结果另需 O(k) |
| `count(key)` | O(log n + k) | 唯一键容器中 k 至多为 1 |
| `map::at`、`map::operator[]` | O(log n) | `[]` 可能插入 |
| `erase(key)` | O(log n + k) | 删除所有等价键 |
| `erase(it)` | 均摊 O(1) | 已知有效位置，不含查找成本 |
| `erase(first, last)` | O(log n + k) | 删除半开区间 |
| 完整遍历、`clear()` | O(n) | 访问或销毁全部元素 |
| 从 n 个元素的区间构造 | 一般 O(n log n)，按目标比较器排好序时 O(n) | 适用于区间构造函数 |

例如 `multiset` 中有 10 万个相同的键，只想知道它们是否存在时优先用 `contains` 或 `find`。`count` 要给出准确数量，开销可能随匹配项数增长。

## 十、搜索树与底层实现

C++ 标准规定了排序、复杂度与迭代器等可观察行为，未指定这四种容器必须采用哪一种树。常见实现采用**红黑树**。下面用默认升序的二叉搜索树说明查找和遍历。

```text
          4
        /   \
       2     6
      / \   / \
     1   3 5   7
```

- **查找 5**：从 4 向右走到 6，再向左走到 5。每次比较都能排除一侧子树。
- **中序遍历**：依次访问左子树、根、右子树，得到 `1 2 3 4 5 6 7`。允许重复键时，等价元素连续出现。
- **退化问题**：对普通二叉搜索树依次插入 `1 2 3 4 5`，可能形成单链，查找最坏为 O(n)。

### 红黑树怎样限制树高？

常见定义中，每个节点为红或黑，根和空叶子（NIL）为黑色，红节点不能有红孩子，从任一节点到其各个后代空叶子的路径有相同数量的黑节点。由此可以推出树高至多为 `2 log₂(n + 1)`。插入或删除后，可通过旋转与重新着色恢复这些性质。

AVL 树要求每个节点左右子树的高度差不超过 1，平衡条件更严格。两者都能提供对数级查找、插入和删除。红黑树在树高和更新时的平衡维护之间取得折中，节点式存储也便于在旋转时保留已有元素的地址。具体性能取决于实现和负载。

### map 与 set 如何复用一棵树的实现？

可以把**节点存什么**、**怎样取得键**和**是否允许等价键**分开设计：

| 类型 | 节点中的元素 | 提取比较用的键 | 插入策略 |
| --- | --- | --- | --- |
| `set` | `Key` | 元素本身 | 唯一键 |
| `multiset` | `Key` | 元素本身 | 允许等价键 |
| `map` | `pair<const Key, T>` | `value.first` | 唯一键 |
| `multimap` | `pair<const Key, T>` | `value.first` | 允许等价键 |

这样查找、旋转、迭代器移动等逻辑就能共享。修改 `map` 的 `second` 不改变键之间的顺序，这也解释了为什么容器允许直接更新值。

## 十一、C++17 与 C++20 实用接口

| 版本 | 接口或语法 | 适用场景 |
| --- | --- | --- |
| C++17 | `auto [it, inserted]`、`const auto& [k, v]` | 接收插入结果、遍历键值对 |
| C++17 | `try_emplace`、`insert_or_assign` | 分别表达“只在缺失时创建”和“写入或更新” |
| C++17 | `extract`、`merge` | 取出节点改键、在兼容容器之间转移节点 |
| C++20 | `contains` | 判断键是否存在 |
| C++20 | `std::erase_if` | 按条件批量删除并返回删除数量 |

### 改键时如何处理冲突？

`extract` 把元素从容器取出，返回拥有该节点的句柄。`map` 的节点可以通过 `key()` 修改键，`set` 的节点通过 `value()` 修改值。对于唯一键容器，无提示的节点插入失败时，**返回结果的 `node` 仍持有未插入的节点**。直接丢弃返回结果会销毁该节点。

```cpp
std::map<std::string, int> scores{{"alice", 90}, {"bob", 85}};
std::string target = "bob";
auto node = scores.extract("alice");
if (!node.empty()) {
    node.key().swap(target); // target 现在保存原键 "alice"
    auto result = scores.insert(std::move(node));
    if (!result.inserted) {
        result.node.key().swap(target);
        scores.insert(std::move(result.node)); // 冲突时恢复原记录
    }
}
// "alice" 和 "bob" 的分数均保持不变
```

节点转移可以复用原来的节点。跨容器转移非空节点或使用 `merge` 时要保证分配器相等。

### 合并与批量删除

```cpp
std::set<int> dest{1, 2};
std::set<int> src{2, 3, 4};
dest.merge(src); // dest = {1, 2, 3, 4}，冲突的 2 留在 src 中
auto n = std::erase_if(dest, [](int x) { return x % 2 == 0; });
// n == 2，dest = {1, 3}
```

## 十二、容器选型

| 使用需求 | 首选 | 注意点 |
| --- | --- | --- |
| 顺序存放、随机访问 | `vector` | 已知规模可预留容量，编译期定长可用 `array` |
| 频繁在两端增删 | `deque` | 不保证整体连续 |
| 已知位置频繁增删，要求其他元素的迭代器稳定 | `list` | 先定位的成本可能高于增删本身 |
| 去重并有序输出 | `set` | 去重规则由比较器决定 |
| 保留重复项，还要查询前驱、后继 | `multiset` | 按键删除会删掉整组 |
| 键唯一，要按键遍历或查询区间 | `map` | 只读时避免下标访问 |
| 一个键对应多条独立记录 | `multimap` | 常用 `equal_range` 访问整组 |
| 一个键对应一个可按下标访问的列表 | `map<Key, vector<T>>` | 组内可单独排序，注意 `vector` 扩容 |
| 只需精确查找，无排序要求 | `unordered_set` 或 `unordered_map` | 自定义哈希和相等谓词必须一致 |
| 批量构建、后续主要查询 | 已排序的 `vector` | 二分查找快，中间插入通常需要搬移元素 |

最后一种方案适合静态整数集合。`std::unique` 会把保留项移到前部并返回新的逻辑末尾，需要再调用 `erase` 缩短容器。

```cpp
std::vector<int> v{4, 2, 4, 1};
std::sort(v.begin(), v.end());
v.erase(std::unique(v.begin(), v.end()), v.end()); // 1 2 4
bool exists = std::binary_search(v.begin(), v.end(), 2); // true
```
