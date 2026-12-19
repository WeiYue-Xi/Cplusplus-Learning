# AVL 树进阶学习指南

> 本文档是 [README.md](README.md) 的进阶配套资料，集中收录入门篇中拆出的数学证明、删除操作、内存管理、完整参考实现及大规模测试内容，便于在掌握插入与旋转后进一步深入。
> - **当前项目边界说明**：项目中的 [src/AVLTree.h](src/AVLTree.h) 仅包含结点定义与 `Insert` 的前半段，[main.cpp](main.cpp) 为空入口；本文档第 5 节的完整 `AVLTree.h` 与第 6 节的测试代码均为**教学参考实现**。

---

## 目录

- [1. AVL 树高度的严格数学证明](#1-avl-树高度的严格数学证明)
- [2. AVL 树删除操作及六种失衡情况](#2-avl-树删除操作及六种失衡情况)
- [3. 内存管理、深拷贝与异常安全](#3-内存管理深拷贝与异常安全)
- [4. 两种 AVL 树实现风格对照](#4-两种-avl-树实现风格对照)
- [5. AVL 树完整参考实现](#5-avl-树完整参考实现)
- [6. 大规模随机测试、差分测试与性能测试](#6-大规模随机测试差分测试与性能测试)

---

## 1. AVL 树高度的严格数学证明

### 1.1 高度约定与最少结点数递推

约定**空树高度为 `0`**，**单个叶子结点高度为 `1`**，非空结点高度为 `max(height(left), height(right)) + 1`。

设 `N(h)` 表示高度为 `h` 的 AVL 树所包含的最少结点数：
- `h = 0`（空树）：`N(0) = 0`
- `h = 1`（仅根结点）：`N(1) = 1`
- `h >= 2`：为了在高度达到 `h` 且满足 `|BF| <= 1` 的前提下使结点数最少，根结点的一侧子树高度取 `h - 1`（最少 `N(h - 1)` 个结点），另一侧取最小合法高度 `h - 2`（最少 `N(h - 2)` 个结点），再加上根结点本身：

```text
N(0) = 0,  N(1) = 1,  N(h) = N(h - 1) + N(h - 2) + 1   (h >= 2)
```

#### 不同高度下的最少结点树形结构

```text
h = 0 (0个结点)     h = 1 (1个结点)       h = 2 (2个结点)         h = 3 (4个结点)
   (空树)                10(0)                 10(-1)                 10(-1)
                                              /                      /    \
                                            5(0)                   5(1)   15(0)
                                                                     \
                                                                     7(0)

h = 4 (7个结点)
          10(-1)
         /      \
      5(-1)     15(-1)
      /   \     /
    3(1) 7(0) 12(0)
      \
      4(0)
```

#### 高度 `0 ~ 10` 最少结点数与最多结点数对照表

| 树高 `h` | 最少结点数 `N(h)` | 最多结点数 `2^h - 1` | 对应斐波那契数 `F(h + 2)` |
| :---: | :---: | :---: | :---: |
| `0` | `0` | `0` | `F(2) = 1` |
| `1` | `1` | `1` | `F(3) = 2` |
| `2` | `2` | `3` | `F(4) = 3` |
| `3` | `4` | `7` | `F(5) = 5` |
| `4` | `7` | `15` | `F(6) = 8` |
| `5` | `12` | `31` | `F(7) = 13` |
| `6` | `20` | `63` | `F(8) = 21` |
| `7` | `33` | `127` | `F(9) = 34` |
| `8` | `54` | `255` | `F(10) = 55` |
| `9` | `88` | `511` | `F(11) = 89` |
| `10` | `143` | `1023` | `F(12) = 144` |

### 1.2 与斐波那契数列的关系及 `O(log N)` 上界推导

对递推式两边同时加 `1`：

```text
N(h) + 1 = (N(h - 1) + 1) + (N(h - 2) + 1)
```

令 `M(h) = N(h) + 1`，有 `M(0) = 1 = F(2)`、`M(1) = 2 = F(3)`，且 `M(h) = M(h - 1) + M(h - 2)`（其中 `F(1)=1, F(2)=1, F(3)=2, ...`）。因此：

```text
N(h) = F(h + 2) - 1
```

设黄金分割比 `φ = (1 + √5) / 2 ≈ 1.618`。由比内公式：

```text
F(h + 2) = (φ^(h + 2) - (1 - φ)^(h + 2)) / √5
```

由于 `|1 - φ|^(h + 2) / √5 < 0.5`，并且容易归纳验证对所有 `h >= 0` 均有 `F(h + 2) >= φ^h`（如 `h=0: 1 >= 1`，`h=1: 2 >= 1.618`，`h=2: 3 >= 2.618`）。对于任意包含 `N` 个结点、高度为 `h` 的 AVL 树，必有：

```text
N + 1 >= N(h) + 1 = F(h + 2) >= φ^h
```

两边取以 `φ` 为底的对数，即可得到**严格数学上界不等式**：

```text
h <= log_φ(N + 1)     (其中 φ = (1 + √5) / 2)
```

如果改用常见近似值换算底数（`1 / log₂(φ) ≈ 1.4404`），并结合比内公式省略负指数项，还可以写出工程上常用的**近似估计公式**：

```text
h ≈ 1.44 * log₂(N + 2) - 0.328   （近似估算，不可直接当作严格数学上界）
```

**技术澄清**：最稀疏的 AVL 树（斐波那契树）并非完全二叉树，其树高高于完全二叉树的 `⌊log₂ N⌋ + 1`，但受上述严格不等式约束，仍然保持在 `Θ(log N)` 级别。

---

## 2. AVL 树删除操作及六种失衡情况

删除操作与插入的最大区别在于：**插入最多只需一次单旋或一次双旋就能恢复原本高度；而删除可能导致局部子树高度减 `1`，从而向上引发连续多次旋转（最多 `O(log N)` 次）**。

### 2.1 BST 删除基础情况与替换策略

1. **不存在的结点**：查找不到直接返回 `false`。
2. **叶子结点**：直接置空父结点对应孩子并释放（若同时为根则 `_root = nullptr`）。
3. **只有一个孩子的结点**：用唯一孩子 `child` 顶替 `cur` 接入 `parent`，并维护 `child->_parent = parent`。
4. **具有两个孩子的结点**：用**中序前驱**（左子树最大结点，右孩子必为空）或**中序后继**（右子树最小结点，左孩子必为空）替换 `cur->_kv`，再转为删除该替换结点。本文采用**中序后继 `minRight`**。
5. **删除根结点**：
   - 若根有两孩子，替换值后实际删的是深层后继，`parent != nullptr`，正常向上回溯；
   - 若根至多一个孩子（`parent == nullptr`），更新 `_root = child` 与 `child->_parent = nullptr` 后释放原根直接返回 `true`。

### 2.2 回溯起点与 `nullptr == nullptr` 陷阱

- **回溯起点**：双孩子删除时，真正被释放的是**替换结点 `minRight`**，因此必须从 `minRight` 的父结点开始回溯。
- **指针陷阱**：摘除叶子结点时，`child` 为 `nullptr`。如果在修改父指针后才去循环里写 `cur == parent->_left`，当 `parent` 的另一侧刚好也是 `nullptr` 时，`nullptr == nullptr` 会误判为 `true`！
- **正确做法**：修改孩子指针前先记录 `bool fromLeft = (cur == parent->_left);`。

### 2.3 删除后的平衡因子更新规则（`BF = 右 - 左`）

- 左子树高度减 `1`（`fromLeft == true`）→ `parent->_bf++`；
- 右子树高度减 `1`（`fromLeft == false`）→ `parent->_bf--`。

| 更新前 `_bf` | 更新后 `_bf` | 子树高度变化 | 下一步动作与原因 |
| :---: | :---: | :--- | :--- |
| `0` | **`1` 或 `-1`** | 另一侧高度未变，**总高度不变** | **立即停止回溯（`break`）** |
| `1` 或 `-1` | **`0`** | 较高侧变矮，**总高度减 `1`** | **继续向上回溯** |
| `1` 或 `-1` | **`2` 或 `-2`** | 较矮侧又变矮，已失衡 | **旋转**：根据较高孩子 `_bf` 决定是否继续回溯 |

### 2.4 六种删除失衡情况完整分析

#### 情况 1：`parent BF = -2`，左孩子 `BF = -1`（右单旋，高度减 1，继续回溯）

- **示例**：插入 `20, 10, 30, 5`，删除 `30`。

```text
删除 30 前 (树高3):        删除 30 后失衡 (20:-2, 10:-1):       RotateR(20) 后 (树高2):
      20(-1)                         20(-2) <-- parent                  10(0)
     /      \                       /                                  /     \
  10(-1)   30(0)                 10(-1) <-- subL                     5(0)    20(0)
  /                              /
5(0)                           5(0)
```

- **变化**：`RotateR(20)` 后 `10->_bf = 0`、`20->_bf = 0`；树高由 `3 -> 2`（减 `1`），**需继续向上回溯**。

#### 情况 2：`parent BF = -2`，左孩子 `BF = 0`（右单旋，高度不变，停止回溯）

- **示例**：插入 `20, 10, 30, 5, 15`，删除 `30`。

```text
删除 30 前 (树高3):          删除 30 后失衡 (20:-2, 10:0):         RotateR(20) 后 (树高3):
       20(-1)                           20(-2) <-- parent                10(1)
      /      \                         /                                /     \
   10(0)     30(0)                  10(0) <-- subL                    5(0)   20(-1)
   /   \                            /   \                                    /
5(0)  15(0)                      5(0)  15(0)                              15(0)
```

- **关键解析**：为什么不能直接套用插入时 `parent->_bf = subL->_bf = 0` 的清零逻辑？
  因为 `subL->_bf == 0` 说明 `subLR(15)` 与 `subLL(5)` 等高（均为 `h + 1`），`15` 过继给 `20` 后比 `20` 的右子树高 `1` 层，导致 `20->_bf = -1`、`10->_bf = 1`。树高仍为 `3`（**高度不变**），因此旋转并手动修正 `_bf` 后**直接 `break` 停止回溯**。

#### 情况 3：`parent BF = -2`，左孩子 `BF = 1`（左右双旋，高度减 1，继续回溯）

- **示例**：插入 `20, 10, 30, 15`，删除 `30`。

```text
删除 30 前 (树高3):        删除 30 后失衡 (20:-2, 10:1):        RotateLR(20) 后 (树高2):
      20(-1)                         20(-2) <-- parent                 15(0)
     /      \                       /                                 /     \
  10(1)    30(0)                 10(1) <-- subL                    10(0)    20(0)
     \                              \
    15(0)                          15(0) <-- subLR
```

- **变化**：`RotateLR(20)` 复用三种 `_bf` 更新规则；树高由 `3 -> 2`（减 `1`），**需继续向上回溯**。

#### 情况 4：`parent BF = 2`，右孩子 `BF = 1`（左单旋，高度减 1，继续回溯）

- **示例**：插入 `20, 10, 30, 40`，删除 `10`。

```text
删除 10 前 (树高3):        删除 10 后失衡 (20:2, 30:1):         RotateL(20) 后 (树高2):
      20(1)                          20(2) <-- parent                  30(0)
     /     \                            \                             /     \
  10(0)    30(1)                        30(1) <-- subR             20(0)    40(0)
              \                             \
              40(0)                         40(0)
```

- **变化**：`RotateL(20)` 后 `20->_bf = 0`、`30->_bf = 0`；树高由 `3 -> 2`（减 `1`），**需继续向上回溯**。

#### 情况 5：`parent BF = 2`，右孩子 `BF = 0`（左单旋，高度不变，停止回溯）

- **示例**：插入 `20, 10, 30, 25, 40`，删除 `10`。

```text
删除 10 前 (树高3):         删除 10 后失衡 (20:2, 30:0):          RotateL(20) 后 (树高3):
      20(1)                           20(2) <-- parent                  30(-1)
     /     \                             \                             /      \
  10(0)    30(0)                         30(0) <-- subR             20(1)     40(0)
           /   \                         /   \                         \
        25(0)  40(0)                  25(0)  40(0)                    25(0)
```

- **变化**：`RotateL(20)` 后需显式修正 **`20->_bf = 1`**、**`30->_bf = -1`**；树高仍为 `3`（**高度不变**），**直接 `break` 停止回溯**。

#### 情况 6：`parent BF = 2`，右孩子 `BF = -1`（右左双旋，高度减 1，继续回溯）

- **示例**：插入 `20, 10, 30, 25`，删除 `10`。

```text
删除 10 前 (树高3):        删除 10 后失衡 (20:2, 30:-1):        RotateRL(20) 后 (树高2):
      20(1)                          20(2) <-- parent                 25(0)
     /     \                            \                            /     \
  10(0)    30(-1)                       30(-1) <-- subR           20(0)    30(0)
           /                            /
         25(0)                        25(0) <-- subRL
```

- **变化**：`RotateRL(20)` 复用三种 `_bf` 更新规则；树高由 `3 -> 2`（减 `1`），**需继续向上回溯**。

### 2.5 连续多次旋转示例与纠偏

- **纠偏说明**：“删除旋转后必须一直回溯到根结点”这一说法并不准确。精确结论是：**仅当局部高度确实减 `1`（`_bf` 变为 `0`，或失衡旋转时较高孩子 `_bf != 0`）时才继续向上；一旦 `_bf` 变为 `±1` 或旋转时较高孩子 `_bf == 0`，高度不变，应立即停止回溯**。
- **连续旋转示例**：依次插入 `{80, 50, 100, 30, 60, 90, 110, 20, 40, 70, 95, 10}`（树高 `5`）后，执行 `Erase(110)`：
  1. `100` 变为 `-2`（左孩子 `90` 为 `1`），触发第 1 次旋转 `RotateLR(100)`，右子树高度由 `3 -> 2`；
  2. 高度缩水向上传递，根 `80` 变为 `-2`（左孩子 `50` 为 `-1`），触发第 2 次旋转 `RotateR(80)`，整棵树高度由 `5 -> 4`。

### 2.6 `Erase` 代码实现与插删差异对比

`Erase` 完整可编译代码见第 5 节完整参考实现中的 `Erase` 方法。

| 对比维度 | 插入 (`Insert`) | 删除 (`Erase`) |
| :--- | :--- | :--- |
| **高度变化方向** | 子树高度只可能**加 `1`** | 子树高度只可能**减 `1`** |
| **BF 更新方向** | 左插 `--`，右插 `++` | 左删 `++`，右删 `--` |
| **停止回溯条件** | `_bf == 0` 或旋转后 | `_bf == ±1` 或较高孩子 `_bf == 0` 旋转后 |
| **继续回溯条件** | `_bf == ±1` | `_bf == 0` 或较高孩子 `_bf != 0` 旋转后 |
| **较高孩子 `BF == 0`** | 不可能发生 | **可能发生**，单旋后修正为 `±1` 并停止 |
| **最多旋转次数** | 至多 1 次单旋或 1 次双旋 | 最多 `O(log N)` 次连续旋转 |

---

## 3. 内存管理、深拷贝与异常安全

### 3.1 为什么必须手动释放与后序销毁

树结点通过 `new` 动态分配在堆上。若不编写析构函数，离开作用域时仅销毁 `_root` 指针变量，所有堆结点会造成**内存泄漏**。销毁必须采用**后序遍历**（先删左子树、再删右子树、最后 `delete root`），防止先删父结点后访问已释放的左右子指针。

### 3.2 浅拷贝危害与深拷贝实现

若未自定义拷贝构造和赋值运算符，默认按值拷贝 `_root` 指针会导致：
1. 两棵树共享同一批结点，修改一棵会破坏另一棵；
2. 先后析构时同一块内存被 `delete` 两次（**Double Free**），程序崩溃。

#### 正确做法（Rule of Three & 异常安全）

- **`_Copy(const Node* root, Node* parent)`**：前序创建新结点并复制 `_kv` 与 `_bf`，传入当前新结点作为子结点的 `parent` 递归拷贝左右子树，保证 `_parent` 正确；同时用 `try-catch` 在内存分配失败时释放已申请的部分子树，保证异常安全。
- **`operator=`（Copy-and-Swap 惯用法）**：按值传参 `AVLTree<K, V> other` 自动触发深拷贝，交换 `_root` 后由形参 `other` 离开作用域时自动释放旧树。天然免疫**自赋值**（`t = t;`）并具备强异常安全保证。
- **Rule of Five（五法则）**：在 C++11 及以后，可补充移动构造函数 `AVLTree(AVLTree&& other) noexcept` 直接 `O(1)` 接管 `_root` 并将 `other._root` 置为 `nullptr`（若同时提供移动赋值运算符，建议搭配 `const AVLTree&` 与 `AVLTree&&` 两个赋值重载，避免与按值传参产生二义性）。

---

## 4. 两种 AVL 树实现风格对照

| 对比维度 | 三叉链 + `_bf` 增量法（本文风格） | 二叉链 + `height` 递归法 |
| :--- | :--- | :--- |
| **结点字段** | `_left`、`_right`、`_parent`、`_bf` | `left`、`right`、`height` |
| **指针维护** | 旋转和删除时必须同时维护 `_parent` | 无需 `_parent`，指针操作更少 |
| **更新方式** | 迭代沿 `_parent` `++` / `--`，双旋与删除 `BF == 0` 需分类 | 递归回溯统一调用 `updateHeight` 与 `rebalance` |
| **工程优缺点** | 无递归栈开销，但 `_parent` 与 `_bf` 分支极易写错 | 逻辑统一简洁、不易出错，但依赖 `O(log N)` 递归栈 |

> **正负定义与存储方式相互独立**：无论结点存储 `_bf` 还是 `height`，都可以自由选择 `BF = 右 - 左` 或 `BF = 左 - 右`，只要更新、判定和旋转逻辑前后统一即可。
> **工程关联容器说明**：在 C++ 主流标准库实现中，`std::map` 和 `std::set` 通常采用红黑树实现（写入和删除旋转上限为常数级），但 C++ 标准本身只规定了接口语义和复杂度要求，并未强制规定底层必须使用红黑树。

---

## 5. AVL 树完整参考实现

以下为完整、无 `using namespace std;`、可直接按 C++20 编译运行的教学参考实现（含 `O(N)` 一次遍历合法性校验 `_CheckBalance`，避免自顶向下重复求 `_Height` 导致的 `O(N log N) / O(N²)` 开销）：

```cpp
#ifndef AVL_TREE_AVLTREE_H
#define AVL_TREE_AVLTREE_H

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <utility>

template <class K, class V>
struct AVLTreeNode {
    std::pair<K, V> _kv;
    AVLTreeNode<K, V>* _left;
    AVLTreeNode<K, V>* _right;
    AVLTreeNode<K, V>* _parent; // 三叉链指针，用于沿祖先路径回溯更新 _bf
    int _bf;                    // balance factor = 右子树高度 - 左子树高度

    explicit AVLTreeNode(const std::pair<K, V>& kv)
        : _kv(kv)
        , _left(nullptr)
        , _right(nullptr)
        , _parent(nullptr)
        , _bf(0)
    {}
};

template <class K, class V>
class AVLTree {
    typedef AVLTreeNode<K, V> Node;

public:
    AVLTree() = default;

    AVLTree(const AVLTree<K, V>& other) {
        _root = _Copy(other._root, nullptr);
    }

    AVLTree<K, V>& operator=(AVLTree<K, V> other) {
        std::swap(_root, other._root);
        return *this;
    }

    ~AVLTree() {
        _Destroy(_root);
        _root = nullptr;
    }

    bool Insert(const std::pair<K, V>& kv) {
        if (_root == nullptr) {
            _root = new Node(kv);
            return true;
        }

        // 1. 按二叉搜索树规则查找插入位置
        Node* parent = nullptr;
        Node* cur = _root;
        while (cur) {
            if (cur->_kv.first < kv.first) {
                parent = cur;
                cur = cur->_right;
            } else if (cur->_kv.first > kv.first) {
                parent = cur;
                cur = cur->_left;
            } else {
                return false; // 不允许插入重复键
            }
        }

        // 2. 链接新结点并维护 _parent
        cur = new Node(kv);
        if (parent->_kv.first < kv.first) {
            parent->_right = cur;
        } else {
            parent->_left = cur;
        }
        cur->_parent = parent;

        // 3. 沿祖先路径更新平衡因子
        while (parent) {
            if (cur == parent->_left) {
                parent->_bf--;
            } else {
                parent->_bf++;
            }

            if (parent->_bf == 0) {
                break; // 子树高度不变，停止回溯
            } else if (parent->_bf == 1 || parent->_bf == -1) {
                cur = parent;
                parent = parent->_parent;
            } else if (parent->_bf == 2 || parent->_bf == -2) {
                if (parent->_bf == 2 && cur->_bf == 1) {
                    RotateL(parent);
                } else if (parent->_bf == -2 && cur->_bf == -1) {
                    RotateR(parent);
                } else if (parent->_bf == -2 && cur->_bf == 1) {
                    RotateLR(parent);
                } else if (parent->_bf == 2 && cur->_bf == -1) {
                    RotateRL(parent);
                } else {
                    assert(false);
                }
                break; // 插入旋转后高度恢复插入前水平，停止回溯
            } else {
                assert(false);
            }
        }

        return true;
    }

    bool Erase(const K& key) {
        // 1. 查找待删结点
        Node* cur = _root;
        while (cur) {
            if (cur->_kv.first < key) {
                cur = cur->_right;
            } else if (cur->_kv.first > key) {
                cur = cur->_left;
            } else {
                break;
            }
        }
        if (cur == nullptr) {
            return false;
        }

        // 2. 双孩子结点用中序后继替换，转化为至多单孩子删除
        if (cur->_left && cur->_right) {
            Node* minRight = cur->_right;
            while (minRight->_left) {
                minRight = minRight->_left;
            }
            cur->_kv = minRight->_kv;
            cur = minRight;
        }

        // 3. 摘除 cur
        Node* child = cur->_left ? cur->_left : cur->_right;
        Node* parent = cur->_parent;

        if (parent == nullptr) {
            _root = child;
            if (child) {
                child->_parent = nullptr;
            }
            delete cur;
            return true;
        }

        // 先记录被删结点在父结点的哪一侧，防止 child == nullptr 时后续无法判断
        bool fromLeft = (cur == parent->_left);
        if (fromLeft) {
            parent->_left = child;
        } else {
            parent->_right = child;
        }
        if (child) {
            child->_parent = parent;
        }
        delete cur;

        // 4. 沿祖先路径回溯更新平衡因子
        while (parent) {
            if (fromLeft) {
                parent->_bf++;
            } else {
                parent->_bf--;
            }

            if (parent->_bf == 1 || parent->_bf == -1) {
                break; // 总高度不变，停止回溯
            } else if (parent->_bf == 0) {
                Node* sub = parent;
                parent = parent->_parent;
                if (parent) {
                    fromLeft = (sub == parent->_left);
                }
            } else if (parent->_bf == 2 || parent->_bf == -2) {
                Node* newRoot = nullptr;
                if (parent->_bf == 2) {
                    Node* subR = parent->_right;
                    if (subR->_bf == 0) {
                        RotateL(parent);
                        parent->_bf = 1;
                        subR->_bf = -1;
                        break; // 高度不变，停止回溯
                    } else if (subR->_bf == 1) {
                        RotateL(parent);
                        newRoot = subR;
                    } else {
                        Node* subRL = subR->_left;
                        RotateRL(parent);
                        newRoot = subRL;
                    }
                } else {
                    Node* subL = parent->_left;
                    if (subL->_bf == 0) {
                        RotateR(parent);
                        parent->_bf = -1;
                        subL->_bf = 1;
                        break; // 高度不变，停止回溯
                    } else if (subL->_bf == -1) {
                        RotateR(parent);
                        newRoot = subL;
                    } else {
                        Node* subLR = subL->_right;
                        RotateLR(parent);
                        newRoot = subLR;
                    }
                }

                // 较高孩子 _bf != 0 时高度减 1，继续从新子根向上回溯
                parent = newRoot->_parent;
                if (parent) {
                    fromLeft = (newRoot == parent->_left);
                }
            } else {
                assert(false);
            }
        }

        return true;
    }

    Node* Find(const K& key) {
        Node* cur = _root;
        while (cur) {
            if (cur->_kv.first < key) {
                cur = cur->_right;
            } else if (cur->_kv.first > key) {
                cur = cur->_left;
            } else {
                return cur;
            }
        }
        return nullptr;
    }

    const Node* Find(const K& key) const {
        const Node* cur = _root;
        while (cur) {
            if (cur->_kv.first < key) {
                cur = cur->_right;
            } else if (cur->_kv.first > key) {
                cur = cur->_left;
            } else {
                return cur;
            }
        }
        return nullptr;
    }

    void InOrder() const {
        _InOrder(_root);
        std::cout << '\n';
    }

    int Height() const {
        return _Height(_root);
    }

    std::size_t Size() const {
        return _Size(_root);
    }

    // O(N) 一次遍历校验：BST 有序性 + 高度差 + _bf 一致性 + _parent 双向指针
    bool IsBalanceTree() const {
        if (_root && _root->_parent != nullptr) {
            return false;
        }
        int height = 0;
        const K* prevKey = nullptr;
        return _CheckBalance(_root, height, prevKey);
    }

private:
    void RotateR(Node* parent) {
        Node* subL = parent->_left;
        Node* subLR = subL->_right;

        parent->_left = subLR;
        if (subLR) {
            subLR->_parent = parent;
        }

        Node* parentParent = parent->_parent;
        subL->_right = parent;
        parent->_parent = subL;

        if (parentParent == nullptr) {
            _root = subL;
            subL->_parent = nullptr;
        } else {
            if (parent == parentParent->_left) {
                parentParent->_left = subL;
            } else {
                parentParent->_right = subL;
            }
            subL->_parent = parentParent;
        }

        parent->_bf = 0;
        subL->_bf = 0;
    }

    void RotateL(Node* parent) {
        Node* subR = parent->_right;
        Node* subRL = subR->_left;

        parent->_right = subRL;
        if (subRL) {
            subRL->_parent = parent;
        }

        Node* parentParent = parent->_parent;
        subR->_left = parent;
        parent->_parent = subR;

        if (parentParent == nullptr) {
            _root = subR;
            subR->_parent = nullptr;
        } else {
            if (parent == parentParent->_left) {
                parentParent->_left = subR;
            } else {
                parentParent->_right = subR;
            }
            subR->_parent = parentParent;
        }

        parent->_bf = 0;
        subR->_bf = 0;
    }

    void RotateLR(Node* parent) {
        Node* subL = parent->_left;
        Node* subLR = subL->_right;
        int bf = subLR->_bf;

        RotateL(parent->_left);
        RotateR(parent);

        if (bf == 0) {
            subL->_bf = 0;
            subLR->_bf = 0;
            parent->_bf = 0;
        } else if (bf == -1) {
            subL->_bf = 0;
            subLR->_bf = 0;
            parent->_bf = 1;
        } else if (bf == 1) {
            subL->_bf = -1;
            subLR->_bf = 0;
            parent->_bf = 0;
        } else {
            assert(false);
        }
    }

    void RotateRL(Node* parent) {
        Node* subR = parent->_right;
        Node* subRL = subR->_left;
        int bf = subRL->_bf;

        RotateR(parent->_right);
        RotateL(parent);

        if (bf == 0) {
            subR->_bf = 0;
            subRL->_bf = 0;
            parent->_bf = 0;
        } else if (bf == 1) {
            subR->_bf = 0;
            subRL->_bf = 0;
            parent->_bf = -1;
        } else if (bf == -1) {
            subR->_bf = 1;
            subRL->_bf = 0;
            parent->_bf = 0;
        } else {
            assert(false);
        }
    }

    static void _InOrder(const Node* root) {
        if (root == nullptr) {
            return;
        }
        _InOrder(root->_left);
        std::cout << root->_kv.first << ':' << root->_kv.second << ' ';
        _InOrder(root->_right);
    }

    static int _Height(const Node* root) {
        if (root == nullptr) {
            return 0;
        }
        int leftHeight = _Height(root->_left);
        int rightHeight = _Height(root->_right);
        return (leftHeight > rightHeight ? leftHeight : rightHeight) + 1;
    }

    static std::size_t _Size(const Node* root) {
        if (root == nullptr) {
            return 0;
        }
        return 1 + _Size(root->_left) + _Size(root->_right);
    }

    static bool _CheckBalance(const Node* root, int& height, const K*& prevKey) {
        if (root == nullptr) {
            height = 0;
            return true;
        }

        if (root->_left && root->_left->_parent != root) {
            return false;
        }
        int leftHeight = 0;
        if (!_CheckBalance(root->_left, leftHeight, prevKey)) {
            return false;
        }

        if (prevKey != nullptr && !(*prevKey < root->_kv.first)) {
            return false;
        }
        prevKey = &root->_kv.first;

        if (root->_right && root->_right->_parent != root) {
            return false;
        }
        int rightHeight = 0;
        if (!_CheckBalance(root->_right, rightHeight, prevKey)) {
            return false;
        }

        int diff = rightHeight - leftHeight;
        if (std::abs(diff) >= 2 || root->_bf != diff) {
            return false;
        }

        height = std::max(leftHeight, rightHeight) + 1;
        return true;
    }

    static Node* _Copy(const Node* root, Node* parent) {
        if (root == nullptr) {
            return nullptr;
        }
        Node* newNode = new Node(root->_kv);
        newNode->_bf = root->_bf;
        newNode->_parent = parent;
        try {
            newNode->_left = _Copy(root->_left, newNode);
            newNode->_right = _Copy(root->_right, newNode);
        } catch (...) {
            _Destroy(newNode);
            throw;
        }
        return newNode;
    }

    static void _Destroy(Node* root) {
        if (root == nullptr) {
            return;
        }
        _Destroy(root->_left);
        _Destroy(root->_right);
        delete root;
    }

private:
    Node* _root = nullptr;
};

#endif // AVL_TREE_AVLTREE_H
```

---

## 6. 大规模随机测试、差分测试与性能测试

### 6.1 进阶测试代码（与 `std::map` 差分对拍 + 压测）

> 说明：测试代码使用自定义 `CHECK` 宏替代 `assert`，将具有副作用的 `Insert`、`Erase` 与结果检查拆开，确保在 Debug 与 Release（`-O2 -DNDEBUG`）模式下均真正执行所有操作并校验结果。

```cpp
#include "AVLTree.h"

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <map>
#include <random>
#include <vector>

#define CHECK(expr)                                                      \
    do {                                                                 \
        if (!(expr)) {                                                   \
            std::cerr << "Check failed: " << #expr                       \
                      << " (line " << __LINE__ << ")\n";                 \
            std::abort();                                                \
        }                                                                \
    } while (false)

void TestDeleteCasesAndSixImbalances() {
    // 1. 删除六种失衡情况
    {
        AVLTree<int, int> t;
        for (int k : {20, 10, 30, 5}) {
            bool ok = t.Insert({k, k});
            CHECK(ok);
        }
        bool erased = t.Erase(30);
        CHECK(erased);
        CHECK(t.IsBalanceTree());
        CHECK(t.Height() == 2); // -2 / -1
    }
    {
        AVLTree<int, int> t;
        for (int k : {20, 10, 30, 5, 15}) {
            bool ok = t.Insert({k, k});
            CHECK(ok);
        }
        bool erased = t.Erase(30);
        CHECK(erased);
        CHECK(t.IsBalanceTree());
        CHECK(t.Height() == 3); // -2 / 0
    }
    {
        AVLTree<int, int> t;
        for (int k : {20, 10, 30, 15}) {
            bool ok = t.Insert({k, k});
            CHECK(ok);
        }
        bool erased = t.Erase(30);
        CHECK(erased);
        CHECK(t.IsBalanceTree());
        CHECK(t.Height() == 2); // -2 / 1
    }
    {
        AVLTree<int, int> t;
        for (int k : {20, 10, 30, 40}) {
            bool ok = t.Insert({k, k});
            CHECK(ok);
        }
        bool erased = t.Erase(10);
        CHECK(erased);
        CHECK(t.IsBalanceTree());
        CHECK(t.Height() == 2); // 2 / 1
    }
    {
        AVLTree<int, int> t;
        for (int k : {20, 10, 30, 25, 40}) {
            bool ok = t.Insert({k, k});
            CHECK(ok);
        }
        bool erased = t.Erase(10);
        CHECK(erased);
        CHECK(t.IsBalanceTree());
        CHECK(t.Height() == 3); // 2 / 0
    }
    {
        AVLTree<int, int> t;
        for (int k : {20, 10, 30, 25}) {
            bool ok = t.Insert({k, k});
            CHECK(ok);
        }
        bool erased = t.Erase(10);
        CHECK(erased);
        CHECK(t.IsBalanceTree());
        CHECK(t.Height() == 2); // 2 / -1
    }

    // 2. 删除不存在的结点
    {
        AVLTree<int, int> t;
        bool ok = t.Insert({10, 10});
        CHECK(ok);
        bool missingErased = t.Erase(999);
        CHECK(!missingErased);
        CHECK(t.Size() == 1);
        CHECK(t.IsBalanceTree());
    }

    // 3. 连续删除触发两次旋转（树高 5 -> 4）
    {
        AVLTree<int, int> t;
        for (int k : {80, 50, 100, 30, 60, 90, 110, 20, 40, 70, 95, 10}) {
            bool ok = t.Insert({k, k});
            CHECK(ok);
        }
        CHECK(t.Height() == 5);
        CHECK(t.IsBalanceTree());
        bool erased = t.Erase(110);
        CHECK(erased);
        CHECK(t.Height() == 4);
        CHECK(t.IsBalanceTree());
    }
}

void TestCopyAndDifferential() {
    // 拷贝构造、赋值与自赋值
    AVLTree<int, int> t1;
    for (int k : {16, 3, 7, 11, 9, 26, 18, 14, 15}) {
        bool ok = t1.Insert({k, k * 10});
        CHECK(ok);
    }
    AVLTree<int, int> t2(t1);
    AVLTree<int, int> t3;
    t3 = t1;
    t3 = t3;

    bool erasedCopy = t2.Erase(16);
    CHECK(erasedCopy);
    CHECK(t1.Find(16) != nullptr);
    CHECK(t2.Find(16) == nullptr);
    CHECK(t1.IsBalanceTree());
    CHECK(t2.IsBalanceTree());
    CHECK(t3.IsBalanceTree());

    // 随机插删查 5000 步差分对拍 std::map<int, int>
    AVLTree<int, int> avl;
    std::map<int, int> ref;
    std::mt19937 rng(20261219);
    std::uniform_int_distribution<int> keyDist(0, 300);
    std::uniform_int_distribution<int> opDist(0, 2);

    for (int step = 0; step < 5000; ++step) {
        int k = keyDist(rng);
        int op = opDist(rng);
        if (op == 0) {
            bool avlInserted = avl.Insert({k, k + 1});
            bool refInserted = ref.insert({k, k + 1}).second;
            CHECK(avlInserted == refInserted);
        } else if (op == 1) {
            bool avlErased = avl.Erase(k);
            bool refErased = ref.erase(k) > 0;
            CHECK(avlErased == refErased);
        } else {
            auto* node = avl.Find(k);
            auto it = ref.find(k);
            CHECK((node != nullptr) == (it != ref.end()));
            if (node) {
                CHECK(node->_kv.second == it->second);
            }
        }
        CHECK(avl.Size() == ref.size());
        CHECK(avl.IsBalanceTree());
    }
}

void TestBenchmark() {
    constexpr int N = 100000;
    std::vector<int> keys;
    keys.reserve(N);
    std::mt19937 rng(123456);
    for (int i = 0; i < N; ++i) {
        keys.push_back(static_cast<int>(rng() % (N * 10)));
    }

    AVLTree<int, int> avl;
    auto t1 = std::chrono::steady_clock::now();
    for (int k : keys) {
        avl.Insert({k, k});
    }
    auto t2 = std::chrono::steady_clock::now();

    std::size_t hits = 0;
    auto t3 = std::chrono::steady_clock::now();
    for (int k : keys) {
        if (avl.Find(k) != nullptr) {
            ++hits;
        }
    }
    auto t4 = std::chrono::steady_clock::now();

    CHECK(avl.IsBalanceTree());
    CHECK(hits == keys.size());
    std::cout << "[Random N=" << N << "] Size=" << avl.Size()
              << ", Height=" << avl.Height()
              << ", Insert=" << std::chrono::duration_cast<std::chrono::milliseconds>(t2 - t1).count() << " ms"
              << ", Find=" << std::chrono::duration_cast<std::chrono::milliseconds>(t4 - t3).count() << " ms\n";

    AVLTree<int, int> seqAvl;
    auto s1 = std::chrono::steady_clock::now();
    for (int i = 0; i < N; ++i) {
        bool ok = seqAvl.Insert({i, i});
        CHECK(ok);
    }
    auto s2 = std::chrono::steady_clock::now();
    CHECK(seqAvl.IsBalanceTree());
    std::cout << "[Ordered N=" << N << "] Size=" << seqAvl.Size()
              << ", Height=" << seqAvl.Height()
              << ", Insert=" << std::chrono::duration_cast<std::chrono::milliseconds>(s2 - s1).count() << " ms\n";
}

int main() {
    TestDeleteCasesAndSixImbalances();
    TestCopyAndDifferential();
    TestBenchmark();
    std::cout << "All advanced tests passed!\n";
    return 0;
}
```

### 6.2 实测结果与有序数据对比

- **本地实测结果**（MinGW GCC `-std=c++20`）：
  - Release（`-O2 -DNDEBUG`）：`N = 100000` 随机数据 `Size = 95202`、`Height = 20`、`Insert = 27 ms`、`Find = 23 ms`；有序递增 `Size = 100000`、`Height = 17`、`Insert = 7 ms`。
  - Debug（`-g`）：`N = 100000` 随机数据 `Insert = 36 ms`、`Find = 30 ms`；有序递增 `Insert = 9 ms`。
- **普通 BST 理论对比（理论分析，未单独实测）**：
  若向普通 BST 顺序插入 `100000` 个递增键，树会退化成深度 `100000` 的单链表，批量建树退化为 `O(N²)`，且递归遍历/析构极易触发栈溢出；而 AVL 树通过旋转将树高稳定控制在 `17` 层。
