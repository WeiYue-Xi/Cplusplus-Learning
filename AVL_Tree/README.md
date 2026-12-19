# AVL 树学习笔记

> **项目说明**：本文档面向 C++ 数据结构初学者，聚焦 AVL 树最核心的原理、插入、四种旋转与平衡检测。
> - **当前项目实际实现**：[src/AVLTree.h](src/AVLTree.h) 中仅实现了结点 `AVLTreeNode` 与 `Insert` 的前半段（BST 插入和平衡因子更新循环，失衡旋转处目前为注释占位）；[main.cpp](main.cpp) 目前为空白入口。
> - **本文档代码性质**：文中的所有完整函数与测试代码均为**教学参考实现**，与项目保持相同的三叉链命名风格及 `BF = 右子树高度 - 左子树高度` 约定，并改用显式 `std::` 前缀避免头文件命名空间污染。

---

## 1. 为什么需要 AVL 树

### 1.1 普通二叉搜索树（BST）的缺陷

普通二叉搜索树满足“左子树 < 根 < 右子树”，随机插入时树高接近对数级，效率很高。但如果按**严格递增或严格递减**的顺序插入数据（例如依次插入 `1, 2, 3, 4`），所有结点都会一直挂在同一侧，树直接退化成单链表：

```text
1 -> 2 -> 3 -> 4   (退化成单链表，树高 h = N)
```

即使数据只是**接近有序**，普通 BST 通常也会严重倾斜、高度远高于 `O(log N)`。此时查找和插入的最坏时间复杂度都会跌落到 `O(N)`。

### 1.2 AVL 树的引入与平衡因子

为了避免退化，苏联科学家 G. M. Adelson-Velsky 和 E. M. Landis 于 1962 年提出了最早的自平衡二叉搜索树——**AVL 树**。它要求：
1. 左右子树本身都是 AVL 树；
2. 任意结点的左右子树高度差的绝对值不超过 `1`。

为了方便观察高度差，通常给每个结点引入**平衡因子（Balance Factor, BF）**，本文统一约定：

```text
BF(node) = 右子树高度 - 左子树高度
```

合法 AVL 树中每个结点的 `_bf` 只能取 **`-1`、`0`、`1`**：
- `_bf == 0`：左右一样高；
- `_bf == 1`：右子树比左子树高 `1`；
- `_bf == -1`：左子树比右子树高 `1`；
- `_bf == ±2`：高度差达到 `2`，已经失衡，必须立刻旋转调整。

> **思考：为什么不要求高度差为 `0`，而是允许不超过 `1`？**
> 因为很多结点数量在结构上根本做不到高度差为 `0`。例如 `2` 个结点（根 + 1 个孩子）或 `4` 个结点时，最优高度差只能是 `1`。只有结点数恰好是满二叉树 `2^h - 1` 时才能所有结点都为 `0`。

### 1.3 高度与复杂度的直观理解

约定**空树高度为 `0`**，**叶子结点高度为 `1`**。若想用最少的结点搭出一棵高度为 `h` 的合法 AVL 树，根的一侧子树高度取 `h - 1`，另一侧取最小合法高度 `h - 2`，再加上根本身，得到递推公式：

```text
N(0) = 0,  N(1) = 1,  N(h) = N(h - 1) + N(h - 2) + 1   (h >= 2)
```

为什么由此能说明树高是 `O(log N)`？因为高度每增加 `2`，合法的最少结点数 `N(h)` 就会超过原来的 `2` 倍（例如 `h = 2` 至少 `2` 个，`h = 4` 至少 `7` 个，`h = 6` 至少 `20` 个，`h = 8` 至少 `54` 个），即结点数随高度**指数级增长**。反过来，给定 `N` 个结点，树高 `h` 只能随 `N` **对数级增长**，即 **`h = O(log N)`**，因此查找与插入的时间复杂度均稳定在 `O(log N)`（严格数学证明见 [ADVANCED.md](ADVANCED.md#1-avl-树高度的严格数学证明)）。

---

## 2. AVL 树的结点设计

为了在插入后能顺着祖先路径**从下往上**更新平衡因子，结点采用**三叉链**设计（多了一个 `_parent` 指针），并存放键值对 `std::pair<K, V>` 与平衡因子 `_bf`：

```cpp
template <class K, class V>
struct AVLTreeNode {
    std::pair<K, V> _kv;
    AVLTreeNode<K, V>* _left;
    AVLTreeNode<K, V>* _right;
    AVLTreeNode<K, V>* _parent; // 指向父结点，用于插入后向上回溯更新 _bf
    int _bf;                    // balance factor = 右子树高度 - 左子树高度

    explicit AVLTreeNode(const std::pair<K, V>& kv)
        : _kv(kv)
        , _left(nullptr)
        , _right(nullptr)
        , _parent(nullptr)
        , _bf(0)
    {}
};
```

- **为什么需要 `_parent`？** 迭代向上回溯时，只需 `parent = parent->_parent` 就能直接找到父结点，不需要用递归栈或手动建栈记录路径。
- **为什么存 `_bf`？** 直接做 `++` / `--` 就能感知高度变化，不必每次都递归计算左右子树高度。

---

## 3. AVL 树的插入

### 3.1 插入的两大步骤

1. **按 BST 规则插入**：从 `_root` 出发比较 `kv.first`，遇到相等键直接返回 `false`；否则在空位挂入新结点 `cur`（当前正在处理的新结点，初始 `_bf = 0`），并连好 `cur->_parent = parent`（`parent` 为 `cur` 的父结点）。
2. **向上更新平衡因子**：新结点只会影响从它到根路径上祖先的高度，因此沿 `parent` 向上回溯更新 `_bf`。

### 3.2 平衡因子更新规则与三种回溯图解

按照 `BF = 右子树高度 - 左子树高度`：
- `cur` 插在 `parent` **左侧**（左子树变高）→ `parent->_bf--`；
- `cur` 插在 `parent` **右侧**（右子树变高）→ `parent->_bf++`。

| 更新前 `_bf` | 更新后 `_bf` | 子树高度变化 | 下一步动作 |
| :---: | :---: | :--- | :--- |
| `-1` 或 `1` | **`0`** | 矮侧被补齐，**总高度不变** | **停止回溯（`break`）** |
| `0` | **`1` 或 `-1`** | 两边原等高，**总高度加 `1`** | **继续向上更新**（`cur` 与 `parent` 上移） |
| `1` 或 `-1` | **`2` 或 `-2`** | 高侧又增高，**已失衡** | **旋转调平后停止（`break`）** |

#### 情况一：更新后 `BF == 0`，停止回溯

```text
插入 5 前:              插入 5 后:
    20(-1)                  20(-1)  <-- 高度未变，无需再更新
   /      \                /      \
 10(1)    30(0)          10(0)    30(0)  <-- 10 从 1 变为 0，停止回溯
    \                    /   \
    15(0)              5(0)  15(0)
```

- 插入 `5` 前，`10` 左空右高 `1`，所以 `_bf = 1`；插入 `5` 后左右各高 `1`，`10->_bf` 从 `1` 变成 `0`。
- `10` 子树的总高度在插入前后**都是 `2`**，所以 `20` 的左子树高度没有改变，不需要继续更新祖先结点。

#### 情况二：更新后 `BF == ±1`，继续回溯

```text
插入 18 前:                     插入 18 后（cur 与 parent 逐层上移）:
       20(0)                           20(-1) <-- 第3步: parent=20, 0->-1 (到达根部结束)
      /     \                         /      \
   10(0)    30(0)                 10(1)      30(0) <-- 第2步: cur=15, parent=10, 0->1
   /  \     /   \                 /   \      /   \
5(0) 15(0) 25(0) 35(0)         5(0) 15(1) 25(0) 35(0) <-- 第1步: cur=18, parent=15, 0->1
                                       \
                                      18(0)
```

- `15` 原来左右等高（`_bf = 0`），右插 `18` 后高度从 `1` 增至 `2`（`_bf = 1`），导致其父结点 `10` 的右子树也高了 `1` 层；
- 因此必须让 `cur = parent; parent = parent->_parent` 向上推进，依次把 `10` 更新为 `1`、`20` 更新为 `-1`，直到某层变为 `0` 或到达根结点（`parent == nullptr`）。

#### 情况三：更新后 `BF == ±2`，旋转后停止回溯

```text
插入 5 前:         插入 5 后失衡 (40尚未更新):    RotateR(20) 后:
    40(0)              40(0)  <-- 实际高差-1       40(0) <-- 无需更新
   /     \            /     \                     /     \
20(-1)   50(1)     20(-2)   50(1)              10(0)    50(1)
 /          \       /          \               /   \        \
10(0)       60(0) 10(-1)       60(0)         5(0)  20(0)    60(0)
                   /
                 5(0)
```

- 插入 `5` 使 `20` 所在子树高度从 `2` 临时涨到 `3` 并在 `20` 处失衡（`_bf = -2`）；此时回溯尚未走到 `40`，图中 `40(0)` 显示的是尚未更新的 `_bf`（此时实际高度差为 `-1`）；
- 对 `20` 右单旋后，新子根 `10(0)` 的高度**精确降回插入前的 `2`**，祖先 `40` 看到的左子树高度与插入前完全一致，因此旋转一次即可结束，**插入操作至多只需一次单旋或一次双旋**。

### 3.3 `Insert`、`Find` 与 `InOrder` 代码片段

> **注意**：本节及第 4 节给出的代码均为 `class AVLTree` 内的**成员函数片段**（依赖类内 `_root`、`_InOrder` 及各旋转函数），不能直接把片段拼接在类外运行；完整可编译类定义见 [ADVANCED.md](ADVANCED.md#5-avl-树完整参考实现)。

```cpp
bool Insert(const std::pair<K, V>& kv) {
    if (_root == nullptr) {
        _root = new Node(kv);
        return true;
    }

    // 1. 按 BST 规则查找插入位置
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

    // 2. 插入新结点并维护双向链接
    cur = new Node(kv);
    if (parent->_kv.first < kv.first) {
        parent->_right = cur;
    } else {
        parent->_left = cur;
    }
    cur->_parent = parent;

    // 3. 沿 _parent 向上更新平衡因子
    while (parent) {
        if (cur == parent->_left) {
            parent->_bf--;
        } else {
            parent->_bf++;
        }

        if (parent->_bf == 0) {
            break; // 高度不变，更新结束
        } else if (parent->_bf == 1 || parent->_bf == -1) {
            cur = parent;
            parent = parent->_parent; // 高度加1，继续向上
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
            break; // 旋转后高度恢复插入前水平，直接结束
        } else {
            assert(false);
        }
    }
    return true;
}

const Node* Find(const K& key) const {
    const Node* cur = _root;
    while (cur) {
        if (cur->_kv.first < key)      cur = cur->_right;
        else if (cur->_kv.first > key) cur = cur->_left;
        else                           return cur;
    }
    return nullptr;
}

void InOrder() const {
    _InOrder(_root);
    std::cout << '\n';
}
```

> 提示：中序遍历 `_InOrder`（左 → 根 → 右）输出升序只能说明满足 BST 有序性，**不能**单独证明 AVL 树是平衡的（单链表 `1->2->3->4` 中序也是升序）。

---

## 4. AVL 树的四种旋转

当 `parent->_bf` 变成 `±2` 时，根据 `parent` 与较高侧孩子 `cur` 的平衡因子即可判断旋转方式（**插入场景下**：**同号单旋，异号双旋**）：

| 失衡类型 | `parent->_bf` | `cur->_bf` | 旋转方式 |
| :--- | :---: | :---: | :--- |
| **LL 型** | `-2`（左高） | `-1`（左子更左高） | 右单旋 `RotateR(parent)` |
| **RR 型** | `+2`（右高） | `+1`（右子更右高） | 左单旋 `RotateL(parent)` |
| **LR 型** | `-2`（左高） | `+1`（左子却右高） | 左右双旋 `RotateLR(parent)` |
| **RL 型** | `+2`（右高） | `-1`（右子却左高） | 右左双旋 `RotateRL(parent)` |

**旋转代码核心变量含义对照表**：

| 变量名 | 含义说明 |
| :--- | :--- |
| `cur` | 刚插入的新结点，或回溯过程中正在检查的子树根结点 |
| `parent` | 发生失衡（`_bf == ±2`）的局部子树根结点，即旋转轴心 |
| `parentParent` | `parent` 原来的父结点（祖父结点）；若为 `nullptr` 说明 `parent` 是全树根 |
| `subL` / `subR` | `parent` 的左孩子 / 右孩子 |
| `subLR` | `subL` 的右孩子（右单旋中过继给 `parent` 作左孩子，也是 LR 双旋最终的新根） |
| `subRL` | `subR` 的左孩子（左单旋中过继给 `parent` 作右孩子，也是 RL 双旋最终的新根） |

### 4.1 右单旋（LL 型）

- **失衡结点**：`parent`（`_bf == -2`）；**原因**：`subL` 的左子树插入新结点变高；**旋转选择**：右单旋 `RotateR(parent)`；**新子树根**：`subL`。
- **最小示例（依次插入 `30, 20, 10`）**：

```text
插入 10 后失衡:         RotateR(30) 后:
    30(-2) <-- parent       20(0) <-- subL (新根)
    /                       /   \
  20(-1) <-- subL        10(0)  30(0)
  /
10(0)
```

- **通用模型（`a / b / c` 插入前高均为 `h`，在 `a` 中插入后 `a` 高变为 `h + 1`）**：

```text
       10 (parent, -2)                      5 (subL, 0)
      /  \                RotateR(10)      / \
     5    c(h)           ============>  a(h+1) 10 (parent, 0)
    / \                                       /  \
a(h+1) b(subLR, h)                       b(subLR) c(h)
```

- **为什么这样旋既有序又平衡？**
  旋转前后中序序列都是 `[a] < 5 < [b] < 10 < [c]`；旋转后整棵子树高度从 `h + 3` 降回插入前的 `h + 2`，`5` 和 `10` 的 `_bf` 均归 `0`。

```cpp
void RotateR(Node* parent) {
    Node* subL = parent->_left;
    Node* subLR = subL->_right;

    // 1. 将 subLR 过继为 parent 的左孩子；h=0 时 subLR 为空，必须先判空再改 _parent
    parent->_left = subLR;
    if (subLR) {
        subLR->_parent = parent;
    }

    // 2. 提前保存原祖父指针，防止修改 parent->_parent = subL 后丢失上层链接
    Node* parentParent = parent->_parent;
    subL->_right = parent;
    parent->_parent = subL;

    // 3. 将新子根 subL 接回整棵树：若原为树根则更新 _root，否则挂回祖父对应侧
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

    // 4. 更新平衡因子
    parent->_bf = 0;
    subL->_bf = 0;
}
```

### 4.2 左单旋（RR 型）

- **失衡结点**：`parent`（`_bf == +2`）；**原因**：`subR` 的右子树插入新结点变高；**旋转选择**：左单旋 `RotateL(parent)`；**新子树根**：`subR`。
- 与右单旋完全对称。**最小示例（依次插入 `10, 20, 30`）**：

```text
插入 30 后失衡:         RotateL(10) 后:
  10(2) <-- parent          20(0) <-- subR (新根)
     \                      /   \
     20(1) <-- subR      10(0)  30(0)
        \
        30(0)
```

- **通用模型（`a / b / c` 插入前高均为 `h`，在 `a` 中插入后 `a` 高变为 `h + 1`）**：

```text
     10 (parent, 2)                         15 (subR, 0)
    /  \                  RotateL(10)      /  \
 c(h)   15               ============>  10(0)  a(h+1)
       /  \                             /  \
 b(subRL,h) a(h+1)                   c(h)   b(subRL,h)
```

```cpp
void RotateL(Node* parent) {
    Node* subR = parent->_right;
    Node* subRL = subR->_left;

    // 1. 过继 subRL 为 parent 的右孩子，判空后同步 _parent
    parent->_right = subRL;
    if (subRL) {
        subRL->_parent = parent;
    }

    // 2. 提前保存原祖父指针，防止覆盖后无法接回上层
    Node* parentParent = parent->_parent;
    subR->_left = parent;
    parent->_parent = subR;

    // 3. 将新子根 subR 接回整棵树（更新 _root 或祖父左右孩子）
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

    // 4. 更新平衡因子
    parent->_bf = 0;
    subR->_bf = 0;
}
```

### 4.3 左右双旋（LR 型）

- **失衡结点**：`parent`（`_bf == -2`）；**原因**：`subL` 的右子树 `subLR` 插入新结点变高（`subL->_bf == +1`）；**旋转选择**：先对 `subL` 左单旋、再对 `parent` 右单旋；**新子树根**：`subLR`。
- **为什么一次右单旋解决不了？**
  以插入 `30, 10, 20` 为例，结构为 `30(-2) -> left 10(1) -> right 20(0)`。若直接对 `30` 右单旋，会变成 `10(2) -> right 30(-1) -> left 20(0)`，只是把中间结点从左边甩到右边，依然失衡！必须**先对 `10` 左单旋拉直成 LL 形态，再对 `30` 右单旋**。

```text
插入 20 (LR失衡):       RotateL(10) 拉直:     RotateR(30) 后:
    30(-2)                  30(-2)                20(0) <-- subLR (新根)
    /                       /                     /   \
  10(1)                   20(-1)               10(0)  30(0)
     \                    /
     20(0)              10(0)
```

- **通用模型（插入前 `a / c` 高 `h`，`e / f` 高 `h - 1`；插入后 `e` 或 `f` 其中之一高变为 `h`）**：

```text
       10 (parent, -2)                 10                            8 (subLR, 0)
      /  \             RotateL(5)     /  \          RotateR(10)     /  \
     5    c(h)        ===========>   8    c(h)     ============>   5    10
    / \                             / \                           / \   / \
a(h)   8 (subLR)                   5   f                         a(h) e f c(h)
      / \                         / \
     e   f                       a   e
```

> **为什么要提前保存 `subLR->_bf`？** 因为 `RotateL` 和 `RotateR` 末尾都会把旋转结点的 `_bf` 清 `0`，如果不提前用 `int bf = subLR->_bf;` 记下来，双旋后就无法区分新结点到底插在 `e`、插在 `f` 还是 `subLR` 自己。

| 旋转前 `subLR->_bf` | 插入前/后子树高度变化 | `subL->_bf` | `subLR->_bf` | `parent->_bf` |
| :---: | :--- | :---: | :---: | :---: |
| **`-1`** | `h >= 1`，`e` 从 `h - 1` 增为 `h`，`f` 仍为 `h - 1` | `0` | `0` | **`1`** |
| **`1`** | `h >= 1`，`f` 从 `h - 1` 增为 `h`，`e` 仍为 `h - 1` | **`-1`** | `0` | `0` |
| **`0`** | `h = 0`，`a / e / f / c` 全为空，`subLR` 自身即新结点 | `0` | `0` | `0` |

```cpp
void RotateLR(Node* parent) {
    Node* subL = parent->_left;
    Node* subLR = subL->_right;
    int bf = subLR->_bf; // 必须先保存，防止被随后的单旋清零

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
```

### 4.4 右左双旋（RL 型）

- **失衡结点**：`parent`（`_bf == +2`）；**原因**：`subR` 的左子树 `subRL` 插入新结点变高（`subR->_bf == -1`）；**旋转选择**：先对 `subR` 右单旋、再对 `parent` 左单旋；**新子树根**：`subRL`。
- **最小示例（依次插入 `10, 30, 20`）**：

```text
插入 20 (RL失衡):       RotateR(30) 拉直:     RotateL(10) 后:
  10(2)                    10(2)                 20(0) <-- subRL (新根)
     \                        \                  /   \
     30(-1)                   20(1)           10(0)  30(0)
     /                           \
   20(0)                         30(0)
```

- **通用模型（插入前 `a / c` 高 `h`，`e / f` 高 `h - 1`；插入后 `e` 或 `f` 其中之一高变为 `h`）**：

```text
     10 (parent, 2)                   10                            12 (subRL, 0)
    /  \               RotateR(15)   /  \          RotateL(10)      /  \
  c(h)  15            ============> c(h) 12       ============>   10    15
       /  \                             /  \                     / \   / \
  12(subRL) a(h)                       e    15                 c(h) e  f a(h)
     / \                                   / \
    e   f                                 f   a
```

| 旋转前 `subRL->_bf` | 插入前/后子树高度变化 | `parent->_bf` | `subRL->_bf` | `subR->_bf` |
| :---: | :--- | :---: | :---: | :---: |
| **`-1`** | `h >= 1`，`e` 从 `h - 1` 增为 `h`，`f` 仍为 `h - 1` | `0` | `0` | **`1`** |
| **`1`** | `h >= 1`，`f` 从 `h - 1` 增为 `h`，`e` 仍为 `h - 1` | **`-1`** | `0` | `0` |
| **`0`** | `h = 0`，`a / e / f / c` 全为空，`subRL` 自身即新结点 | `0` | `0` | `0` |

```cpp
void RotateRL(Node* parent) {
    Node* subR = parent->_right;
    Node* subRL = subR->_left;
    int bf = subRL->_bf; // 必须先保存，防止被随后的单旋覆盖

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
```

---

## 5. AVL 树的验证与测试

### 5.1 平衡性检测实现

通过递归计算每个结点的真实左右子树高度差 `diff = rightHeight - leftHeight`，反向检查两件事：
1. `std::abs(diff) >= 2`：树是否真的平衡；
2. `root->_bf != diff`：我们维护的 `_bf` 是否与真实高度差一致。

```cpp
int _Height(const Node* root) const {
    if (root == nullptr) return 0;
    int leftHeight = _Height(root->_left);
    int rightHeight = _Height(root->_right);
    return (leftHeight > rightHeight ? leftHeight : rightHeight) + 1;
}

bool _IsBalanceTree(const Node* root) const {
    if (root == nullptr) return true;

    int leftHeight = _Height(root->_left);
    int rightHeight = _Height(root->_right);
    int diff = rightHeight - leftHeight;

    if (std::abs(diff) >= 2) {
        std::cout << root->_kv.first << " 高度差异常\n";
        return false;
    }
    if (root->_bf != diff) {
        std::cout << root->_kv.first << " 平衡因子异常\n";
        return false;
    }
    return _IsBalanceTree(root->_left) && _IsBalanceTree(root->_right);
}
```

*(注：该实现清晰易懂，但存在重复计算高度的开销；一次遍历 `O(N)` 优化版见 [ADVANCED.md](ADVANCED.md#5-avl-树完整参考实现)。)*

### 5.2 如何编译运行测试

1. 当前项目中的 [src/AVLTree.h](src/AVLTree.h) 尚未完成旋转、`Erase`、遍历、校验与内存管理，[main.cpp](main.cpp) 也还是空入口。
2. 要运行下方测试，请先从 [ADVANCED.md](ADVANCED.md#5-avl-树完整参考实现) 复制完整参考代码保存为 `AVLTree.h`，将下方代码保存为 `test.cpp`（与 `AVLTree.h` 同目录），然后用 C++20 编译并运行：
   - Debug 模式：`g++ -std=c++20 test.cpp -o test`，Windows 下运行 `.\test.exe`（Linux/macOS 下 `./test`）
   - Release 模式：`g++ -std=c++20 -O2 -DNDEBUG test.cpp -o test`，Windows 下运行 `.\test.exe`
3. 注意测试代码使用 `CHECK` 宏，并**把 `Insert` 等带副作用的操作与检查语句拆开**，确保开启 `-DNDEBUG` 时也不会跳过插入操作。

```cpp
#include "AVLTree.h"
#include <cstdlib>
#include <iostream>
#include <vector>

#define CHECK(expr)                                                    \
    do {                                                               \
        if (!(expr)) {                                                 \
            std::cerr << "Check failed: " << #expr                     \
                      << " (line " << __LINE__ << ")\n";               \
            std::abort();                                              \
        }                                                              \
    } while (false)

void TestFourRotations() {
    // 分别测试 LL / RR / LR / RL 四种最小失衡序列
    for (const auto& seq : { std::vector<int>{30, 20, 10},
                             std::vector<int>{10, 20, 30},
                             std::vector<int>{30, 10, 20},
                             std::vector<int>{10, 30, 20} }) {
        AVLTree<int, int> t;
        for (int k : seq) {
            bool inserted = t.Insert({k, k});
            CHECK(inserted);
        }
        CHECK(t.IsBalanceTree());
    }
}

void TestBasicComprehensive() {
    AVLTree<int, int> t;
    // 含双旋触发的典型测试序列
    int a[] = {4, 2, 6, 1, 3, 5, 15, 7, 16, 14};
    for (int e : a) {
        bool inserted = t.Insert({e, e * 10});
        CHECK(inserted);
    }

    bool dupInserted = t.Insert({6, 999});
    CHECK(!dupInserted);                // 重复键插入失败
    CHECK(t.Find(14) != nullptr);       // 查找成功
    CHECK(t.Find(14)->_kv.second == 140);
    CHECK(t.Find(99) == nullptr);       // 查找失败
    CHECK(t.IsBalanceTree());

    t.InOrder(); // 预期输出: 1:10 2:20 3:30 4:40 5:50 6:60 7:70 14:140 15:150 16:160
}

int main() {
    TestFourRotations();
    TestBasicComprehensive();
    std::cout << "All basic AVLTree tests passed!\n";
    return 0;
}
```

---

## 6. 常见错误与核心知识点总结

### 6.1 初学者常见错误速查表

| 常见错误 | 错误原因与后果 | 正确做法 |
| :--- | :--- | :--- |
| **BF 正负号搞反** | 混用“右减左”与“左减右”，失衡时朝反方向旋转 | 统一 `BF = 右 - 左`：左插 `--`，右插 `++` |
| **转移子树未判空** | `h = 0` 时 `subLR`/`subRL` 为 `nullptr`，直接解引用崩溃 | 必须先 `if (subLR)` / `if (subRL)` 再改 `_parent` |
| **漏改 `_parent` 或 `_root`** | 旋转后向上回溯走错路径，或根结点丢失上半棵树 | 提前保存 `parentParent`，为 `nullptr` 时更新 `_root` |
| **双旋未提前存 `_bf`** | 单旋会把中间结点 `_bf` 清零，导致三种情况全错 | 进入 `RotateL`/`RotateR` 前先 `int bf = subLR->_bf;` |
| **只看中序判断正确** | 单链表中序也是升序，掩盖未旋转或旋转失败的 Bug | 必须结合 `IsBalanceTree()` 校验高度差与 `_bf` |

### 6.2 BST、AVL 树与红黑树对比

| 对比维度 | 普通 BST | AVL 树 | 红黑树（Red-Black Tree） |
| :--- | :--- | :--- | :--- |
| **平衡条件** | 无平衡限制 | 任意结点左右子树高度差 `<= 1` | 黑高一致、无连续红结点（最长路径 `<= 2 × 最短路径`） |
| **树高与查找** | 极端退化 `O(N)` | `O(log N)`（最坏树高更矮） | `O(log N)`（最坏树高略高于 AVL） |
| **插删旋转次数** | `0` | 插入至多 2 次；删除最坏 `O(log N)` 次 | 插入至多 2 次；删除至多 3 次（多靠变色修复） |
| **适用场景** | 数据近似随机 | **读多写少**（内存索引、静态字典） | **读写均衡或高频增删**（常见标准库 `std::map`/`std::set` 选用） |

> 注：C++ 标准并未强制规定 `std::map` 和 `std::set` 必须使用红黑树实现，只规定了复杂度与语义；而在实际硬件下，查询耗时还受缓存局部性和读写比例影响，不能绝对化认为 AVL 树在所有场景下都比红黑树更快。

### 6.3 优缺点与核心复习速查

- **优缺点与场景**：AVL 树不管插入顺序如何都能把树高稳定控制在 `O(log N)`（具体树形仍会随插入顺序变化），在纯查询、读多写少场景中表现优异；但删除可能触发多次旋转、三叉链指针细节多，写多场景通常优先选用红黑树。

| 复习项目 | 核心要点速记 |
| :--- | :--- |
| **1. 定义** | 空树，或左右子树均为 AVL 树且任意结点左右高度差绝对值 `<= 1` 的 BST |
| **2. BF 公式** | `BF = 右子树高度 - 左子树高度`（合法值 `-1 / 0 / 1`） |
| **3. 更新规则** | 左插 `parent->_bf--`，右插 `parent->_bf++` |
| **4. 插入回溯** | 变 `0` 停止；变 `±1` 继续向上；变 `±2` 旋转后停止 |
| **5. 旋转判定（插入）** | **同号单旋，异号双旋**：`(-2,-1)` 右单旋；`(+2,+1)` 左单旋；`(-2,+1)` 左右双旋；`(+2,-1)` 右左双旋 |
| **6. 易漏父指针** | 转移子树 `subLR`/`subRL` 的 `_parent`、`parent->_parent`、`subL`/`subR->_parent`（以及全树根 `_root`） |
| **7. 中序 vs 平衡** | 中序有序只能证明 BST 性质，不能证明平衡；必须额外检查高度差与 `_bf` |
| **8. 时间复杂度** | 查找、插入、删除的最坏时间复杂度均为 `O(log N)` |

---

## 7. 进阶学习

在掌握本文的插入与旋转后，可以继续阅读 [ADVANCED.md](ADVANCED.md) 学习以下进阶内容：

1. [AVL 树高度的严格数学证明](ADVANCED.md#1-avl-树高度的严格数学证明)（比内公式、黄金分割比推导与 `0 ~ 10` 层节点数对照表）
2. [AVL 树删除操作及六种失衡情况](ADVANCED.md#2-avl-树删除操作及六种失衡情况)（替换策略、较高孩子 `BF == 0` 特殊处理、连续旋转与 `Erase` 代码）
3. [内存管理、深拷贝与异常安全](ADVANCED.md#3-内存管理深拷贝与异常安全)（后序析构、浅拷贝危害、Copy-and-Swap 与 Rule of Three / Five）
4. [两种 AVL 树实现风格对照](ADVANCED.md#4-两种-avl-树实现风格对照)（三叉链 `_bf` 增量法 vs 二叉链 `height` 递归法）
5. [AVL 树完整参考实现](ADVANCED.md#5-avl-树完整参考实现)（包含增删查、遍历、`O(N)` 校验与内存管理的完整 `AVLTree.h`）
6. [大规模随机测试、差分测试与性能测试](ADVANCED.md#6-大规模随机测试差分测试与性能测试)（对拍 `std::map` 与 `100000` 规模实测）
