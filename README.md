# C++学习

这里按学习顺序整理 C++ 笔记、练习和数据结构实现。点击主题进入笔记或章节目录，点击右侧链接直接阅读源码或流程图。

## 学习目录

| 顺序 | 主题 | 学习重点 | 代码与图解 |
| ---: | --- | --- | --- |
| 1 | [C++ 入门](CppOutset/README.md) | 命名空间、输入输出、缺省参数、函数重载、引用、`inline` 与 `nullptr` | [Outset.h](CppOutset/Outset.h) · [Outset.cpp](CppOutset/Outset.cpp) |
| 2 | [类和对象](Classes_And_Objects/README.md) | 构造与析构、初始化列表、运算符重载、静态成员与友元 | [Object.h](Classes_And_Objects/Object.h) · [Object.cpp](Classes_And_Objects/Object.cpp) |
| 3 | [日期类练习](Classes_And_Objects/Date/) | 日期运算、比较与输入输出 | [日期类实现](Classes_And_Objects/Date/Date.cpp) · [测试函数](Classes_And_Objects/Date/test.cpp) |
| 4 | [内存管理](Memory_Management/README.md) | `new` 与 `delete`、动态数组、`malloc` 与 `free`、定位 new | [五个示例及学习顺序](Memory_Management/examples/入门示例说明.md) |
| 5 | [模板](Templates/README.md) | 函数模板、实参推导、显式实例化、类模板与特化 | [栈类模板](Templates/main.cpp) |
| 6 | [STL 与 string](CPPString/README.md) | 字符串操作、迭代器、常用算法与自定义字符串类 | [实现详解与流程图](CPPString/string/STRING_IMPLEMENTATION.md) · [源码](CPPString/string/string.cpp) |
| 7 | [动态数组 vector](Vector/README.md) | 扩容、插入、删除与迭代器失效 | [源码](Vector/example/vector.h) · [流程图](Vector/example/flowchart.md) · [迭代器失效](Vector/example/iterator-invalidation.md) |
| 8 | [双向链表 list](List/README.md) | 节点连接、迭代器、插入与删除 | [源码](List/example/list.h) · [流程图](List/example/list-flowcharts.md) |
| 9 | [栈和队列](Stack_queue/README.md) | 容器适配器、后进先出与先进先出 | [栈](Stack_queue/src/stack.h) · [队列](Stack_queue/src/queue.h) |
| 10 | [优先级队列](priority_queue/README.md) | 堆的调整、仿函数、用比较器切换大顶堆与小顶堆 | [源码](priority_queue/src/priority_queue.h) · [流程图](priority_queue/src/priority_queue-flowcharts.md) · [示例](priority_queue/main.cpp) |
| 11 | [继承](Inherit/README.md) | 访问控制、构造与析构顺序、同名隐藏、菱形继承与组合 | [九个示例](Inherit/examples/) |
| 12 | [多态](ploymorphism/README.md) | 静态与动态多态、虚函数重写、虚表与常见陷阱 | [四个示例](ploymorphism/examples/) |
| 13 | [二叉查找树（BST）](binary_search_tree/) | 用父节点指针完成插入、按键查找、递归删除与中序遍历 | [BinarySearchTree.h](binary_search_tree/example/BinarySearchTree.h) |
| 14 | [map 与 set](Map_And_Set/README.md) | 序列式与关联式容器对比、`set` 与 `map` 核心用法、自定义排序与严格弱序 | [知识点笔记](Map_And_Set/README.md) · [示例入口](Map_And_Set/main.cpp) |
| 15 | [AVL 树](AVL_Tree/README.md) | 平衡因子与三叉链、插入回溯、LL/RR/LR/RL 四种旋转原理与实现要点 | [知识点笔记](AVL_Tree/README.md) · [进阶指南](AVL_Tree/ADVANCED.md) · [流程图](AVL_Tree/FLOWCHART.md) · [源码](AVL_Tree/src/AVLTree.h) · [示例入口](AVL_Tree/main.cpp) |

## 目录结构与构建

各章独立编译，仓库根目录没有统一的 `CMakeLists.txt`。使用支持 C++20 的编译器，按章节选择构建方式。

| 构建方式 | 章节目录 |
| --- | --- |
| CMake 3.20 或更高版本 | `Memory_Management/`、`CPPString/`、`priority_queue/` |
| CMake 4.0 或更高版本 | `CppOutset/`、`List/`、`Stack_queue/`、`Inherit/`、`ploymorphism/`、`binary_search_tree/`、`Map_And_Set/`、`AVL_Tree/` |
| 直接编译章节入口 `main.cpp` | `Classes_And_Objects/`、`Templates/`、`Vector/` |

例如，在仓库根目录运行以下命令即可构建优先级队列示例。切换章节时，将两条命令中的 `priority_queue` 都换成目标目录名，避免不同章节共用构建缓存。

```sh
cmake -S priority_queue -B build/priority_queue
cmake --build build/priority_queue
```

日期类练习位于 `Classes_And_Objects/Date/`。[test.cpp](Classes_And_Objects/Date/test.cpp) 提供 `test()` 函数，需要在程序入口调用，并与 `Date.cpp` 一起编译。

## 二叉查找树练习

二叉查找树的实现集中在 [BinarySearchTree.h](binary_search_tree/example/BinarySearchTree.h) 中。当前章节的 [main.cpp](binary_search_tree/main.cpp) 只输出问候语。要观察删除根节点后树的变化，可以在仓库根目录新建 `bst_demo.cpp`，写入以下代码。

```cpp
#include <iostream>
#include "binary_search_tree/example/BinarySearchTree.h"

int main()
{
    BinarySearchTree<int> tree;
    int keys[] = {50, 30, 70, 20, 40, 60, 80, 65};
    for (int key : keys)
        tree.Insert(key);

    tree.InOrder();  // 20 30 40 50 60 65 70 80
    std::cout << '\n';

    tree.Erase(50);
    tree.InOrder();  // 20 30 40 60 65 70 80
    std::cout << '\n';
}
```

在仓库根目录用 GCC 编译并运行示例。Windows 下可用 `./bst_demo.exe` 启动程序。

```sh
g++ -std=c++20 bst_demo.cpp -o bst_demo
./bst_demo
```

删除 `50` 时，`Erase` 用右子树的最小值 `60` 替换根节点的键，再把原来 `60` 的右孩子 `65` 接到 `70` 的左侧。对比两次输出，检查 `50` 是否消失、`65` 是否保留，以及其余键是否仍然升序排列。

## 仓库来源与历史

本仓库通过 Git subtree 导入以下仓库的 `main` 分支，保留了原始提交、作者和时间。

| 导入目录 | 来源仓库 | 导入时的提交 |
| --- | --- | --- |
| `CppOutset/` | [WeiYue-Xi/CppOutset](https://github.com/WeiYue-Xi/CppOutset) | `c0df33c` |
| `Classes_And_Objects/` | [WeiYue-Xi/Classes_And_Objects](https://github.com/WeiYue-Xi/Classes_And_Objects) | `67c1e80` |

`Memory_Management/`、`Templates/`、`CPPString/`、`Vector/`、`List/`、`Stack_queue/`、`priority_queue/`、`Inherit/`、`ploymorphism/`、`binary_search_tree/`、`Map_And_Set/`、`AVL_Tree/` 是后续直接加入本仓库的章节。

源码和笔记保留在各自目录，类和对象笔记中的图片使用仓库内的相对路径。历史提交中的路径仍为原仓库路径，可通过 `git log --all --graph --oneline` 查看完整的合并历史。
