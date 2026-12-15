# 二叉搜索树 BST · 头文件流程图

对应 [BinarySearchTree.h](BinarySearchTree.h) 中的 `BSTNode<K>` 和 `BST<K>`。菱形表示判断，回到同一判断框的箭头表示循环。图中的“左孩子”和“右孩子”分别对应 `_left` 和 `_right`。

| 操作 | 流程图 | 实现方式 |
| --- | --- | --- |
| 创建树与节点 | [初始化](#init) | 根指针和新节点的两个孩子指针初始为空 |
| `Insert` | [插入](#insert) | 循环定位空位，再连接新节点 |
| `Find` | [查找](#find) | 循环比较，只移动 `cur` |
| `Erase` | [定位目标](#locate) → [寻找后继](#successor) → [接回孩子](#relink) | 非递归，目标不足两个孩子时跳过第二步 |
| `InOrder` | [中序遍历](#inorder) | 递归，左子树 → 根 → 右子树 |
| `~BST`、`Destroy` | [释放节点](#destroy) | 递归，左子树 → 右子树 → 根 |

<a id="init"></a>

## 1. 初始化空树与创建节点

[节点构造函数](BinarySearchTree.h#L17-L20) · [树的构造函数](BinarySearchTree.h#L29) · [根指针](BinarySearchTree.h#L179)

```mermaid
flowchart TD
    A(["创建 BST 对象"]) --> B["_root = nullptr"]
    B --> C["空树，尚未创建节点"]
    C --> D["首次调用 Insert(key)"]
    D --> E["new Node(key)"]
    E --> F["_key 保存 key"]
    F --> G["_left 和 _right 均为 nullptr"]
    G --> H(["_root 指向新节点"])
```

`Node` 是 `BSTNode<K>` 的别名。之后每次成功插入也会构造一个新节点，但连接它的是父节点的孩子指针。

<a id="insert"></a>

## 2. Insert · 找到空位并连接节点

[公开入口](BinarySearchTree.h#L40-L43) · [插入实现](BinarySearchTree.h#L119-L155)

```mermaid
flowchart TD
    A(["Insert(key)"]) --> B["调用 Insert(_root, key)"]
    B --> C{"root 为空？"}
    C -->|是| D["root = new Node(key)"]
    D --> E(["返回 true"])
    C -->|否| F["parent = nullptr，cur = root"]
    F --> G{"cur 为空？"}
    G -->|否| H{"key 与当前键比较"}
    H -->|更小| I["parent = cur，再让 cur 指向左孩子"]
    H -->|更大| J["parent = cur，再让 cur 指向右孩子"]
    H -->|相等| K(["重复键，返回 false"])
    I --> G
    J --> G
    G -->|是| L["cur = new Node(key)"]
    L --> M{"key 大于父节点的键？"}
    M -->|是| N["父节点的右指针指向 cur"]
    M -->|否| O["父节点的左指针指向 cur"]
    N --> P(["返回 true"])
    O --> P
```

**为什么要保存 `parent`？** 以根为 `50`、左孩子为 `30`、`30` 的右孩子为 `40` 的树为例。插入 `35` 时，指针依次变化如下。

| 阶段 | `parent` 指向 | `cur` 指向 |
| --- | --- | --- |
| 开始查找 | 空 | 50 |
| 从 50 向左 | 50 | 30 |
| 从 30 向右 | 30 | 40 |
| 从 40 向左 | 40 | 空 |
| 创建新节点 | 40 | 35 |

最后还要执行 `parent->_left = cur`。只给局部变量 `cur` 赋值，树中的 `40` 仍然找不到 `35`。空树分支可以直接修改 `root`，因为它是 `_root` 的引用；但需要注意这里的私有 `Insert` 是迭代实现而非递归，这个引用参数只在空树时修改 `_root`，不像递归版那样也会指向父节点的孩子指针（`Erase` 则是直接访问 `_root`）。

<a id="find"></a>

## 3. Find · 判断键是否存在

[查找实现](BinarySearchTree.h#L45-L58)

```mermaid
flowchart TD
    A(["Find(key)"]) --> B["cur = _root"]
    B --> C{"cur 为空？"}
    C -->|是| D(["未找到，返回 false"])
    C -->|否| E{"key 与当前键比较"}
    E -->|更小| F["cur 指向左孩子"]
    E -->|更大| G["cur 指向右孩子"]
    E -->|相等| H(["找到，返回 true"])
    F --> C
    G --> C
```

`Find` 只读取节点。找到相等的键或走到空指针就返回，无需修改父节点的连接。

<a id="locate"></a>

## 4. Erase · 非递归删除

### 4.1 定位目标节点

[查找目标并记录父节点](BinarySearchTree.h#L60-L87)

```mermaid
flowchart TD
    A(["Erase(key)"]) --> B["parent = nullptr，cur = _root"]
    B --> C{"cur 为空？"}
    C -->|是| D(["未找到，返回 false"])
    C -->|否| E{"key 与当前键比较"}
    E -->|更小| F["parent = cur，再让 cur 指向左孩子"]
    E -->|更大| G["parent = cur，再让 cur 指向右孩子"]
    F --> C
    G --> C
    E -->|相等| H["退出查找循环"]
    H --> I{"左右孩子都存在？"}
    I -->|是| J(["进入 4.2，寻找后继"])
    I -->|否| K(["直接进入 4.3，接回孩子"])
```

<a id="successor"></a>

### 4.2 两个孩子时，改为删除中序后继

[寻找右子树的最小节点](BinarySearchTree.h#L88-L98)

```mermaid
flowchart TD
    A(["cur 指向有两个孩子的目标"]) --> B["target = cur，保存原目标"]
    B --> C["parent = cur"]
    C --> D["cur 指向目标的右孩子"]
    D --> E{"cur 有左孩子？"}
    E -->|是| F["parent = cur"]
    F --> G["cur 指向左孩子"]
    G --> E
    E -->|否| H["cur 是中序后继"]
    H --> I["把 cur 的键复制到 target"]
    I --> J(["进入 4.3，摘下原后继 cur"])
```

后继是右子树中最小的节点，必定没有左孩子。若目标的右孩子本身就是后继，循环会执行 **0 次**。提前执行 `parent = cur`，才能在下一步正确修改目标的右指针。

<a id="relink"></a>

### 4.3 接回孩子并释放节点

[选择替代节点并更新指针](BinarySearchTree.h#L100-L111)

```mermaid
flowchart TD
    A(["cur 是实际要释放的节点"]) --> B{"cur 有左孩子？"}
    B -->|是| C["child 指向左孩子"]
    B -->|否| D["child 指向右孩子，允许为空"]
    C --> E{"parent 为空？"}
    D --> E
    E -->|是| F["_root = child"]
    E -->|否| G{"cur 是 parent 的左孩子？"}
    G -->|是| H["父节点的左指针改为 child"]
    G -->|否| I["父节点的右指针改为 child"]
    F --> J["delete cur"]
    H --> J
    I --> J
    J --> K(["返回 true"])
```

判断左右时使用指针地址 `parent->_left == cur`。复制后继的键后，两个不同节点可能暂时拥有相同的键。先接好 `child`，再释放 `cur`。

### 4.4 跟踪删除根节点 50 的全过程

下图沿用 [TestBST](../main.cpp#L4-L31) 的插入顺序。为了看清后继的变化，直接从初始树删除 `50`。左子树在这次删除中保持不变。

```text
        删除前                       删除后

           50                          60
         /    \                      /    \
       30      70                  30      70
      /  \    /  \                /  \    /  \
     20  40  60  80              20  40  65  80
               \
                65
```

| 执行位置 | `target` 指向 | `parent` 指向 | `cur` 指向 | 发生的变化 |
| --- | --- | --- | --- | --- |
| 找到目标 | 未进入分支（未声明） | 空 | 根 50 | 两个孩子都存在 |
| 进入右子树 | 根 50 | 根 50 | 70 | 准备向左走 |
| 找到后继 | 根 50 | 70 | 60 | 后继没有左孩子 |
| 复制键 | 根 60 | 70 | 原后继 60 | 根节点的地址不变 |
| 接回右孩子 | 根 60 | 70 | 原后继 60 | `70` 的左指针改为指向 `65` |
| 释放后继 | 根 60 | 70 | 已释放，不再访问 | 返回 `true` |

**删除根节点不一定要改 `_root`。** 根只有零个或一个孩子时，需要改根指针。根有两个孩子时，这份实现保留根节点，修改它的键，释放的是原后继节点。

<a id="inorder"></a>

## 5. InOrder · 递归中序遍历

[公开入口](BinarySearchTree.h#L113-L116) · [递归函数](BinarySearchTree.h#L157-L166)

```mermaid
flowchart TD
    A(["tree.InOrder()"]) --> B["调用 InOrder(_root)"]
    B --> C{"当前子树的 root 为空？"}
    C -->|是| D(["返回调用处"])
    C -->|否| E[["递归遍历左子树"]]
    E --> F["输出当前节点的键和空格"]
    F --> G[["递归遍历右子树"]]
    G --> D
```

双边框表示递归调用。每次调用都从判断当前子树是否为空开始，返回后接着执行下一步。对 4.4 中删除前的树，中序输出为 `20 30 40 50 60 65 70 80`。

<a id="destroy"></a>

## 6. Destroy · 后序释放节点

[析构函数](BinarySearchTree.h#L35-L38) · [递归释放](BinarySearchTree.h#L168-L177)

```mermaid
flowchart TD
    A(["树对象析构，调用 ~BST()"]) --> B["调用 Destroy(_root)"]
    B --> C{"当前子树的 root 为空？"}
    C -->|是| D(["返回调用处"])
    C -->|否| E[["递归释放左子树"]]
    E --> F[["递归释放右子树"]]
    F --> G["delete root"]
    G --> D
```

对 4.4 中删除前的树，释放顺序为 `20 → 40 → 30 → 65 → 60 → 80 → 70 → 50`。最后才释放父节点，才能在递归前安全地读取两个孩子的地址。
