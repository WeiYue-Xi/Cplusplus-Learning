# AVLTree 头文件流程图解

按 [src/AVLTree.h](src/AVLTree.h) 的实际执行顺序阅读。第一次学可以先跟着 `30, 10, 20` 走一遍第 2 节，再到第 3.3 节看为什么要转两次。

**读图约定**　菱形表示判断，矩形表示操作，圆角框表示入口、返回或转到另一张图。图中的 `assert(false)` 标记正常情况下不应出现的状态，只有启用断言时才会中止程序。

## 目录

- [1. 结点与函数调用关系](#1-结点与函数调用关系)
- [2. 插入 Insert](#2-插入-insert)
- [3. 四种旋转](#3-四种旋转)
- [4. 删除 Erase](#4-删除-erase)
- [5. 查找与递归操作](#5-查找与递归操作)
- [6. 合法性检测 IsBalanceTree](#6-合法性检测-isbalancetree)
- [7. 析构与内存释放](#7-析构与内存释放)
- [8. 回溯与复杂度速查](#8-回溯与复杂度速查)
- [9. 跟着 main.cpp 验证](#9-跟着-maincpp-验证)

## 1. 结点与函数调用关系

### 1.1 空树和新结点

[默认构造与拷贝限制](src/AVLTree.h#L33-L40) · [根指针初值](src/AVLTree.h#L477-L479) · [结点构造](src/AVLTree.h#L15-L31)

创建空树时只有一个空的 `_root` 指针。执行 `new Node(kv)` 时才会分配结点。当前类用 `= delete` 禁用了拷贝构造和拷贝赋值。

```mermaid
%%{init: {'htmlLabels':false,'flowchart':{'htmlLabels':false,'nodeSpacing':30,'rankSpacing':34},'themeVariables':{'fontSize':'16px'}}}%%
flowchart TD
    A(["构造 AVLTree"]) --> B["_root = nullptr"]
    B --> C(["空树，尚无结点"])
    D(["new Node(kv)"]) --> E["_kv 保存键值对 kv"]
    E --> F["_left、_right、_parent 都为 nullptr"]
    F --> G["_bf = 0"]
    G --> H(["交给 Insert 接入树中"])
```

### 1.2 从公开接口找到实现

箭头表示调用关系。`Insert` 和 `Erase` 各自写了查找循环，两者都可以调用四个旋转函数。双旋会依次调用两个单旋。

```mermaid
%%{init: {'htmlLabels':false,'flowchart':{'htmlLabels':false,'nodeSpacing':30,'rankSpacing':34},'themeVariables':{'fontSize':'16px'}}}%%
flowchart LR
    I["Insert"] --> S["RotateL / RotateR"]
    I --> D["RotateLR / RotateRL"]
    E["Erase"] --> S
    E --> D
    D --> S
    F["Find 两个重载"] --> Loop["在函数内循环比较键"]
    O["InOrder"] --> O1["_InOrder"]
    H["Height"] --> H1["_Height"]
    N["Size"] --> N1["_Size"]
    C["IsBalanceTree"] --> C1["_CheckBalance"]
    X["~AVLTree"] --> X1["_Destroy"]
```

### 1.3 先认清指针

全文采用 **`BF = 右子树高度 - 左子树高度`**。空树高 `0`，叶子高 `1`。`_bf` 是结点中保存的平衡因子。插入或删除时，只有一侧的高度发生变化，才需要更新上一层。

| 变量 | 指向谁或记录什么 |
|---|---|
| `_root` / `root` | 整棵树的根 / 本次递归处理的子树根 |
| `cur` | 查找时的当前结点，插入回溯时是刚变高的子树根，删除时最终指向实际释放的结点 |
| `parent` / `parentParent` | 当前处理的父结点 / 旋转前该父结点的父结点 |
| `subL` / `subR` | `parent` 的左孩子 / 右孩子 |
| `subLR` / `subRL` | 左孩子的右孩子 / 右孩子的左孩子 |
| `minRight` / `child` | 右子树中键最小的结点 / 接替被删结点的孩子，后者可能为空 |
| `fromLeft` | 删除后变矮的是否为当前 `parent` 的左子树 |
| `newRoot` | 删除旋转后需要继续回溯时，保存新的局部子树根 |

## 2. 插入 Insert

### 2.1 找到空位

[Insert 第 47～66 行](src/AVLTree.h#L47-L66)。比较的是键 `kv.first`。重复键返回 `false`，原值保留。

```mermaid
%%{init: {'htmlLabels':false,'flowchart':{'htmlLabels':false,'nodeSpacing':30,'rankSpacing':34},'themeVariables':{'fontSize':'16px'}}}%%
flowchart TD
    Start(["Insert(kv)"]) --> Empty{"_root 为空？"}
    Empty -->|是| NewRoot["_root = new Node(kv)"] --> Ok(["返回 true"])
    Empty -->|否| Init["parent = nullptr<br/>cur = _root"]
    Init --> Loop{"cur 为空？"}
    Loop -->|是| Link(["进入 2.2，parent 是最后访问的结点"])
    Loop -->|否| Cmp{"新键与当前键比较"}
    Cmp -->|新键较大| R["parent = cur<br/>cur = cur->_right"] --> Loop
    Cmp -->|新键较小| L["parent = cur<br/>cur = cur->_left"] --> Loop
    Cmp -->|相等| Dup(["返回 false"])
```

### 2.2 接上新结点

[Insert 第 68～75 行](src/AVLTree.h#L68-L75)。向下的孩子指针和向上的父指针都要连好。

```mermaid
%%{init: {'htmlLabels':false,'flowchart':{'htmlLabels':false,'nodeSpacing':30,'rankSpacing':34},'themeVariables':{'fontSize':'16px'}}}%%
flowchart TD
    A["cur = new Node(kv)"] --> B{"新键大于 parent 的键？"}
    B -->|是| C["parent->_right = cur"]
    B -->|否| D["parent->_left = cur"]
    C --> E["cur->_parent = parent"]
    D --> E
    E --> F(["进入 2.3，从 parent 开始回溯"])
```

### 2.3 哪一层可以停止

[Insert 第 77～113 行](src/AVLTree.h#L77-L113)。每轮先确认变高的是哪一侧，再判断当前子树的总高度有没有变化。

```mermaid
%%{init: {'htmlLabels':false,'flowchart':{'htmlLabels':false,'nodeSpacing':30,'rankSpacing':34},'themeVariables':{'fontSize':'16px'}}}%%
flowchart TD
    Loop{"parent 为空？"} -->|是| Done(["返回 true"])
    Loop -->|否| Side{"cur == parent->_left？"}
    Side -->|是| Dec["parent->_bf--"]
    Side -->|否| Inc["parent->_bf++"]
    Dec --> Check{"更新后的 parent->_bf"}
    Inc --> Check
    Check -->|0| Stop["矮侧补齐，高度不变"] --> Done
    Check -->|±1| Up["高度增加 1<br/>cur = parent<br/>parent = parent->_parent"] --> Loop
    Check -->|±2| Rot(["进入 2.4 选择旋转"])
    Check -->|其他| Err(["assert(false)"])
```

### 2.4 选择旋转

[Insert 第 92～106 行](src/AVLTree.h#L92-L106)。**插入时，同号单旋，异号双旋。** 下面只列合法组合。若 `cur->_bf` 既不是 `-1` 也不是 `1`，源码会执行 `assert(false)`。

```mermaid
%%{init: {'htmlLabels':false,'flowchart':{'htmlLabels':false,'nodeSpacing':30,'rankSpacing':34},'themeVariables':{'fontSize':'16px'}}}%%
flowchart TD
    A{"parent->_bf"} -->|−2| B{"左孩子 cur 的 _bf"}
    A -->|+2| C{"右孩子 cur 的 _bf"}
    B -->|−1| LL["LL · RotateR(parent)"]
    B -->|+1| LR["LR · RotateLR(parent)"]
    C -->|−1| RL["RL · RotateRL(parent)"]
    C -->|+1| RR["RR · RotateL(parent)"]
    LL --> D["子树高度恢复到插入前，停止回溯"]
    LR --> D
    RL --> D
    RR --> D
    D --> E(["返回 true"])
```

## 3. 四种旋转

树形图中的数字是键。`a、b、c` 代表可能为空的子树。沿中序读一次，可以检查旋转前后键的顺序是否一致。单旋会把两个结点的 `_bf` 清零，双旋和删除的特殊分支还会在此基础上调整。

### 3.1 右单旋 RotateR

[RotateR 第 284～315 行](src/AVLTree.h#L284-L315)。`20` 升为新根。因为 `b` 中的键介于 `20` 和 `30` 之间，所以 `b` 要接到 `30` 的左侧。

```text
      30              20
     /  \            /  \
   20    c    →     a    30
  /  \                  /  \
 a    b                b    c
```

```mermaid
%%{init: {'htmlLabels':false,'flowchart':{'htmlLabels':false,'nodeSpacing':30,'rankSpacing':34},'themeVariables':{'fontSize':'16px'}}}%%
flowchart TD
    A["subL = parent->_left<br/>subLR = subL->_right"] --> B["parent->_left = subLR"]
    B --> C{"subLR 非空？"}
    C -->|是| D["subLR->_parent = parent"] --> E
    C -->|否| E["parentParent = parent->_parent"]
    E --> F["subL->_right = parent<br/>parent->_parent = subL"]
    F --> G{"parentParent 为空？"}
    G -->|是| H["_root = subL<br/>subL->_parent = nullptr"]
    G -->|否| I{"parent 原来是祖父的左孩子？"}
    I -->|是| J["parentParent->_left = subL"]
    I -->|否| K["parentParent->_right = subL"]
    J --> M["subL->_parent = parentParent"]
    K --> M
    M --> N["parent->_bf = 0<br/>subL->_bf = 0"]
    H --> N
```

### 3.2 左单旋 RotateL

[RotateL 第 317～348 行](src/AVLTree.h#L317-L348)。这次 `20` 从右侧升上来，`b` 成为 `10` 的右子树。

```text
    10                   20
   /  \                 /  \
  a    20      →      10    c
      /  \           /  \
     b    c         a    b
```

```mermaid
%%{init: {'htmlLabels':false,'flowchart':{'htmlLabels':false,'nodeSpacing':30,'rankSpacing':34},'themeVariables':{'fontSize':'16px'}}}%%
flowchart TD
    A["subR = parent->_right<br/>subRL = subR->_left"] --> B["parent->_right = subRL"]
    B --> C{"subRL 非空？"}
    C -->|是| D["subRL->_parent = parent"] --> E
    C -->|否| E["parentParent = parent->_parent"]
    E --> F["subR->_left = parent<br/>parent->_parent = subR"]
    F --> G{"parentParent 为空？"}
    G -->|是| H["_root = subR<br/>subR->_parent = nullptr"]
    G -->|否| I{"parent 原来是祖父的左孩子？"}
    I -->|是| J["parentParent->_left = subR"]
    I -->|否| K["parentParent->_right = subR"]
    J --> M["subR->_parent = parentParent"]
    K --> M
    M --> N["parent->_bf = 0<br/>subR->_bf = 0"]
    H --> N
```

**检查指针**　两种单旋都要先保存 `parentParent`，再覆盖 `parent->_parent`。接回祖父时，用 `parent == parentParent->_left` 判断原来的位置。

### 3.3 左右双旋 RotateLR

[RotateLR 第 350～374 行](src/AVLTree.h#L350-L374)。依次插入 `30, 10, 20`，回溯到 `30` 时它的 BF 为 `-2`，左孩子 `10` 的 BF 为 `+1`。先左旋 `10`，再右旋 `30`。

```text
      30             30             20
     /              /              /  \
   10       →     20       →     10    30
     \           /
      20       10
```

```mermaid
%%{init: {'htmlLabels':false,'flowchart':{'htmlLabels':false,'nodeSpacing':30,'rankSpacing':34},'themeVariables':{'fontSize':'16px'}}}%%
flowchart TD
    A["subL = parent->_left<br/>subLR = subL->_right"] --> B["保存 bf = subLR->_bf"]
    B --> C["RotateL(parent->_left)"] --> D["RotateR(parent)"]
    D --> E{"保存的 bf"}
    E -->|0| F["subL->_bf = 0<br/>subLR->_bf = 0<br/>parent->_bf = 0"]
    E -->|−1| G["subL->_bf = 0<br/>subLR->_bf = 0<br/>parent->_bf = 1"]
    E -->|+1| H["subL->_bf = -1<br/>subLR->_bf = 0<br/>parent->_bf = 0"]
    E -->|其他| X(["assert(false)"])
```

例中 `20` 就是新结点，旋转前 `bf = 0`，所以走第一条分支。若中间结点已有子树，必须在第一次单旋清零之前保存它的 `_bf`。

### 3.4 右左双旋 RotateRL

[RotateRL 第 376～400 行](src/AVLTree.h#L376-L400)。依次插入 `10, 30, 20`，先右旋 `30`，再左旋 `10`。新根是原来的 `subRL`。

```text
  10             10                  20
    \              \                /  \
     30     →       20      →     10    30
    /                 \
  20                   30
```

```mermaid
%%{init: {'htmlLabels':false,'flowchart':{'htmlLabels':false,'nodeSpacing':30,'rankSpacing':34},'themeVariables':{'fontSize':'16px'}}}%%
flowchart TD
    A["subR = parent->_right<br/>subRL = subR->_left"] --> B["保存 bf = subRL->_bf"]
    B --> C["RotateR(parent->_right)"] --> D["RotateL(parent)"]
    D --> E{"保存的 bf"}
    E -->|0| F["subR->_bf = 0<br/>subRL->_bf = 0<br/>parent->_bf = 0"]
    E -->|+1| G["subR->_bf = 0<br/>subRL->_bf = 0<br/>parent->_bf = -1"]
    E -->|−1| H["subR->_bf = 1<br/>subRL->_bf = 0<br/>parent->_bf = 0"]
    E -->|其他| X(["assert(false)"])
```

## 4. 删除 Erase

删除分两件事。先确定**实际释放哪个结点**，再从它的父结点开始，沿着**变矮的那一侧**向上更新。只有局部高度继续降低，才需要处理上一层。

### 4.1 找到实际要释放的结点

[Erase 第 115～139 行](src/AVLTree.h#L115-L139)。查找时使用第 5.1 节相同的比较规则。若目标有两个孩子，先把中序后继的**整个键值对**复制过来，再让 `cur` 指向后继。

```mermaid
%%{init: {'htmlLabels':false,'flowchart':{'htmlLabels':false,'nodeSpacing':30,'rankSpacing':34},'themeVariables':{'fontSize':'16px'}}}%%
flowchart TD
    A(["Erase(key)"]) --> B["从 _root 开始按键查找 cur"]
    B --> C{"cur 为空？"}
    C -->|是| D(["返回 false"])
    C -->|否| E{"左右孩子都存在？"}
    E -->|否| J(["进入 4.2，此时 cur 至多有一个孩子"])
    E -->|是| F["minRight = cur->_right"]
    F --> G{"minRight 有左孩子？"}
    G -->|是| H["minRight = minRight->_left"] --> G
    G -->|否| I["cur->_kv = minRight->_kv<br/>cur = minRight"] --> J
```

例如删除下图中的 `20`。右子树最小的键是 `25`，将它的键值对复制到原根，再摘除原来的 `25`。回溯从 `30` 开始。

```text
        20                    25
       /  \                  /  \
     10    30      →       10    30
          /  \                     \
        25    40                    40
```

### 4.2 摘除结点并接回孩子

[Erase 第 141～164 行](src/AVLTree.h#L141-L164)。`child` 是唯一的孩子，删叶子时为 `nullptr`。**先记录方向，再断开链接**。否则父结点的两侧都可能变成空指针，无法区分刚才删的是哪一侧。

```mermaid
%%{init: {'htmlLabels':false,'flowchart':{'htmlLabels':false,'nodeSpacing':30,'rankSpacing':34},'themeVariables':{'fontSize':'16px'}}}%%
flowchart TD
    A["child 取左孩子，若左空则取右孩子<br/>parent = cur->_parent"] --> B{"parent 为空？"}
    B -->|是| C["_root = child"] --> D{"child 非空？"}
    D -->|是| E["child->_parent = nullptr"] --> F
    D -->|否| F["delete cur"]
    F --> G(["返回 true，无祖先需要更新"])
    B -->|否| H["fromLeft = (cur == parent->_left)"]
    H --> I{"fromLeft 为真？"}
    I -->|是| J["parent->_left = child"]
    I -->|否| K["parent->_right = child"]
    J --> L{"child 非空？"}
    K --> L
    L -->|是| M["child->_parent = parent"] --> N
    L -->|否| N["delete cur"]
    N --> P(["进入 4.3，保留 parent 和 fromLeft"])
```

### 4.3 回溯时更新平衡因子

[Erase 第 166～185 行](src/AVLTree.h#L166-L185) · [循环出口](src/AVLTree.h#L223-L229)。左侧变矮，`右高 - 左高` 增加 1。右侧变矮则减 1。

```mermaid
%%{init: {'htmlLabels':false,'flowchart':{'htmlLabels':false,'nodeSpacing':30,'rankSpacing':34},'themeVariables':{'fontSize':'16px'}}}%%
flowchart TD
    Loop{"parent 为空？"} -->|是| Done(["返回 true"])
    Loop -->|否| Side{"fromLeft 为真？"}
    Side -->|是| Inc["parent->_bf++"] --> Check
    Side -->|否| Dec["parent->_bf--"] --> Check
    Check{"更新后的 parent->_bf"}
    Check -->|±1| Stop["高度未变，停止回溯"] --> Done
    Check -->|0| Up["高度减 1<br/>sub = parent<br/>parent = parent->_parent"]
    Up --> Exists{"parent 非空？"}
    Exists -->|否| Done
    Exists -->|是| Dir["fromLeft = (sub == parent->_left)"] --> Loop
    Check -->|±2| Rot(["进入 4.4，选择旋转"])
    Check -->|其他| Err(["assert(false)"])
```

### 4.4 删除失衡的六种分支

[Erase 第 185～216 行](src/AVLTree.h#L185-L216)。先看 `parent->_bf` 选择左右，再读较高孩子**旋转前**的 `_bf`。若它为 `0`，单旋后还要改写两个平衡因子，子树高度与删除前相同，直接停止。

**右侧高，`parent->_bf == 2`**

```mermaid
%%{init: {'htmlLabels':false,'flowchart':{'htmlLabels':false,'nodeSpacing':30,'rankSpacing':34},'themeVariables':{'fontSize':'16px'}}}%%
flowchart TD
    A["subR = parent->_right"] --> B{"旋转前 subR->_bf"}
    B -->|0| C["RotateL(parent)"]
    C --> D["parent->_bf = 1<br/>subR->_bf = -1"] --> E(["高度不变，返回 true"])
    B -->|+1| F["RotateL(parent)<br/>newRoot = subR"] --> J
    B -->|−1| G["subRL = subR->_left"] --> H["RotateRL(parent)<br/>newRoot = subRL"] --> J
    J(["高度减 1，进入 4.5"])
```

**左侧高，`parent->_bf == -2`**

```mermaid
%%{init: {'htmlLabels':false,'flowchart':{'htmlLabels':false,'nodeSpacing':30,'rankSpacing':34},'themeVariables':{'fontSize':'16px'}}}%%
flowchart TD
    A["subL = parent->_left"] --> B{"旋转前 subL->_bf"}
    B -->|0| C["RotateR(parent)"]
    C --> D["parent->_bf = -1<br/>subL->_bf = 1"] --> E(["高度不变，返回 true"])
    B -->|−1| F["RotateR(parent)<br/>newRoot = subL"] --> J
    B -->|+1| G["subLR = subL->_right"] --> H["RotateLR(parent)<br/>newRoot = subLR"] --> J
    J(["高度减 1，进入 4.5"])
```

### 4.5 旋转后从哪里继续

[Erase 第 218～222 行](src/AVLTree.h#L218-L222)。原来的 `parent` 已经降为新根的孩子。从它向上走会重新进入刚处理完的子树，所以要从 `newRoot` 找上一层。

```mermaid
%%{init: {'htmlLabels':false,'flowchart':{'htmlLabels':false,'nodeSpacing':30,'rankSpacing':34},'themeVariables':{'fontSize':'16px'}}}%%
flowchart TD
    A["parent = newRoot->_parent"] --> B{"parent 为空？"}
    B -->|是| C(["已经到顶，返回 true"])
    B -->|否| D["fromLeft = (newRoot == parent->_left)"]
    D --> E(["回到 4.3，更新上一层的 _bf"])
```

## 5. 查找与递归操作

### 5.1 按键查找 Find

[两个 Find 重载，第 231～257 行](src/AVLTree.h#L231-L257)。普通对象返回 `Node*`，常量对象返回 `const Node*`。两者走相同的查找路径。

```mermaid
%%{init: {'htmlLabels':false,'flowchart':{'htmlLabels':false,'nodeSpacing':30,'rankSpacing':34},'themeVariables':{'fontSize':'16px'}}}%%
flowchart TD
    A["cur = _root"] --> B{"cur 为空？"}
    B -->|是| C(["返回 nullptr"])
    B -->|否| D{"目标键与当前键比较"}
    D -->|目标较大| E["cur = cur->_right"] --> B
    D -->|目标较小| F["cur = cur->_left"] --> B
    D -->|相等| G(["返回 cur"])
```

### 5.2 中序遍历 InOrder

[InOrder](src/AVLTree.h#L259-L262) · [_InOrder](src/AVLTree.h#L402-L409)。`InOrder()` 调用 `_InOrder(_root)`，整棵树遍历结束后再输出一个换行符。

```mermaid
%%{init: {'htmlLabels':false,'flowchart':{'htmlLabels':false,'nodeSpacing':30,'rankSpacing':34},'themeVariables':{'fontSize':'16px'}}}%%
flowchart TD
    A(["_InOrder(root)"]) --> B{"root 为空？"}
    B -->|是| C(["返回调用处"])
    B -->|否| D["递归 _InOrder(root->_left)"]
    D --> E["输出当前结点的 键:值 和空格"]
    E --> F["递归 _InOrder(root->_right)"] --> C
```

### 5.3 树高 Height

[Height](src/AVLTree.h#L264-L266) · [_Height](src/AVLTree.h#L411-L418)。`Height()` 返回 `_Height(_root)`。求最长路径时只取较高的一侧，再加当前结点这一层。

```mermaid
%%{init: {'htmlLabels':false,'flowchart':{'htmlLabels':false,'nodeSpacing':30,'rankSpacing':34},'themeVariables':{'fontSize':'16px'}}}%%
flowchart TD
    A(["_Height(root)"]) --> B{"root 为空？"}
    B -->|是| C(["返回 0"])
    B -->|否| D["leftHeight = _Height(root->_left)"]
    D --> E["rightHeight = _Height(root->_right)"]
    E --> F(["返回 max(leftHeight, rightHeight) + 1"])
```

### 5.4 结点数 Size

[Size](src/AVLTree.h#L268-L270) · [_Size](src/AVLTree.h#L420-L425)。`Size()` 返回 `_Size(_root)`。两侧的结点都要计入，最后加上当前结点。

```mermaid
%%{init: {'htmlLabels':false,'flowchart':{'htmlLabels':false,'nodeSpacing':30,'rankSpacing':34},'themeVariables':{'fontSize':'16px'}}}%%
flowchart TD
    A(["_Size(root)"]) --> B{"root 为空？"}
    B -->|是| C(["返回 0"])
    B -->|否| D["递归求左右子树的结点数 L 和 R"]
    D --> E(["返回 1 + L + R"])
```

**跟一次递归返回**　以第 3.3 节旋转后的树为例。`10` 和 `30` 都是叶子，空孩子返回 `0`，所以两棵叶子子树的高度和结点数都为 `1`。回到根 `20` 时，`Height = max(1, 1) + 1 = 2`，`Size = 1 + 1 + 1 = 3`。

## 6. 合法性检测 IsBalanceTree

### 6.1 先检查整棵树的根

[IsBalanceTree 第 273～281 行](src/AVLTree.h#L273-L281)。根不能有父结点。`prevKey` 在整次遍历中共享，指向上一个按中序访问的键。`height` 由每次递归返回时填写。

```mermaid
%%{init: {'htmlLabels':false,'flowchart':{'htmlLabels':false,'nodeSpacing':30,'rankSpacing':34},'themeVariables':{'fontSize':'16px'}}}%%
flowchart TD
    A(["IsBalanceTree()"]) --> B{"根非空且根的 _parent 非空？"}
    B -->|是| C["输出 root->_parent error"] --> D(["返回 false"])
    B -->|否| E["height = 0<br/>prevKey = nullptr"]
    E --> F(["返回 _CheckBalance(_root, height, prevKey) 的结果"])
```

### 6.2 检查左右指针和键的顺序

[_CheckBalance 第 427～452 行](src/AVLTree.h#L427-L452)。左右子树都从本图入口开始递归。遇到空子树时，只返回当前这一层的结果，调用者还会接着执行。

```mermaid
%%{init: {'htmlLabels':false,'flowchart':{'htmlLabels':false,'nodeSpacing':30,'rankSpacing':34},'themeVariables':{'fontSize':'16px'}}}%%
flowchart TD
    A(["_CheckBalance(root, height, prevKey)"]) --> B{"root 为空？"}
    B -->|是| C(["height = 0，返回 true"])
    B -->|否| D{"左孩子存在且父指针错误？"}
    D -->|是| Fail(["返回 false"])
    D -->|否| E{"左子树递归校验通过？"}
    E -->|否| Fail
    E -->|是| F{"前一个键存在且不小于当前键？"}
    F -->|是| Fail
    F -->|否| G["prevKey 指向 root->_kv.first"]
    G --> H{"右孩子存在且父指针错误？"}
    H -->|是| Fail
    H -->|否| I{"右子树递归校验通过？"}
    I -->|否| Fail
    I -->|是| J(["进入 6.3，核对本结点的高度差"])
```

### 6.3 用真实高度核对平衡因子

[_CheckBalance 第 454～466 行](src/AVLTree.h#L454-L466)。即使中序键严格递增，树也可能失衡。这里复用左右递归返回的 `leftHeight` 和 `rightHeight`，每个结点只需检查一次。

```mermaid
%%{init: {'htmlLabels':false,'flowchart':{'htmlLabels':false,'nodeSpacing':30,'rankSpacing':34},'themeVariables':{'fontSize':'16px'}}}%%
flowchart TD
    A["diff = rightHeight - leftHeight"] --> B{"abs(diff) 至少为 2？"}
    B -->|是| C["输出当前键和 height diff error"] --> Fail(["返回 false"])
    B -->|否| D{"root->_bf 与 diff 一致？"}
    D -->|否| E["输出当前键和 balance factor error"] --> Fail
    D -->|是| F["height = max(leftHeight, rightHeight) + 1"] --> G(["返回 true"])
```

## 7. 析构与内存释放

[析构函数](src/AVLTree.h#L42-L45) · [_Destroy](src/AVLTree.h#L468-L475)。`_Destroy` 按后序释放结点。先处理左右孩子，最后释放当前结点，避免释放后继续访问它的指针。

```mermaid
%%{init: {'htmlLabels':false,'flowchart':{'htmlLabels':false,'nodeSpacing':30,'rankSpacing':34},'themeVariables':{'fontSize':'16px'}}}%%
flowchart TD
    A(["~AVLTree()"]) --> B["调用 _Destroy(_root)"]
    B --> C["整棵树释放完毕<br/>_root = nullptr"] --> D(["析构结束"])
```

```mermaid
%%{init: {'htmlLabels':false,'flowchart':{'htmlLabels':false,'nodeSpacing':30,'rankSpacing':34},'themeVariables':{'fontSize':'16px'}}}%%
flowchart TD
    A(["_Destroy(root)"]) --> B{"root 为空？"}
    B -->|是| C(["返回调用处"])
    B -->|否| D["递归 _Destroy(root->_left)"]
    D --> E["递归 _Destroy(root->_right)"]
    E --> F["delete root"] --> C
```

第 3.3 节那棵树的中序访问顺序为 `10 → 20 → 30`，后序释放顺序为 `10 → 30 → 20`。

## 8. 回溯与复杂度速查

| 判断点 | 插入 | 删除 |
|---|---|---|
| 左子树高度发生变化 | 变高，`_bf--` | 变矮，`_bf++` |
| 右子树高度发生变化 | 变高，`_bf++` | 变矮，`_bf--` |
| 更新后 BF 为 `0` | 停止，高度不变 | 继续，高度减 1 |
| 更新后 BF 为 `±1` | 继续，高度加 1 | 停止，高度不变 |
| 更新后 BF 为 `±2` | 旋转后停止 | 看旋转前较高孩子的 BF，`0` 则单旋后停止，其余旋转后继续 |

| 失衡点 BF | 较高孩子 BF | 类型 | 调用 |
|---|---|---|---|
| `-2` | `-1` | LL | `RotateR` |
| `+2` | `+1` | RR | `RotateL` |
| `-2` | `+1` | LR | `RotateLR` |
| `+2` | `-1` | RL | `RotateRL` |
| `-2` | `0` | 仅删除 | `RotateR`，修正 BF |
| `+2` | `0` | 仅删除 | `RotateL`，修正 BF |

在合法 AVL 树上，设结点数为 `N`，高度为 `h`。下表按单次键比较和键值复制耗时为常数计算，辅助空间包含递归栈。

| 操作 | 最坏时间 | 辅助空间 |
|---|---|---|
| `Find`、`Insert`、`Erase` | `O(log N)` | `O(1)` |
| 一次单旋或双旋 | `O(1)` | `O(1)` |
| `InOrder`、`Height`、`Size`、`IsBalanceTree`、析构 | `O(N)` | `O(h)` |

## 9. 跟着 main.cpp 验证

[main](main.cpp#L19-L40) 依次传入 LL、RR、LR、RL 和两组综合序列。[TestAVLTreeArray](main.cpp#L4-L17) 每次构造一棵新树。当前程序只演示插入和查询结果，删除可以对照第 4 节单独推演。

```mermaid
%%{init: {'htmlLabels':false,'flowchart':{'htmlLabels':false,'nodeSpacing':30,'rankSpacing':34},'themeVariables':{'fontSize':'16px'}}}%%
flowchart TD
    A(["收到一组数组"]) --> B["构造空树 t，i = 0"]
    B --> C{"还有未插入的元素？"}
    C -->|是| D["用 a[i] 同时作为键和值插入<br/>i 加 1"] --> C
    C -->|否| E["InOrder 输出中序序列"]
    E --> F["输出 Size、Height 和 IsBalanceTree"]
    F --> G(["函数返回，局部对象 t 析构"])
```

前四组虽然插入顺序不同，最终都应得到根 `20`、左孩子 `10`、右孩子 `30`。对照输出时，`IsBalanceTree: 1` 表示校验通过。

```text
[LR] InOrder: 10:10 20:20 30:30
Size: 3, Height: 2, IsBalanceTree: 1
```
