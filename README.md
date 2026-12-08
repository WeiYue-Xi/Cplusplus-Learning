# Cplusplus-Learning

C++ 学习笔记与练习代码，按学习阶段整理。

## 学习目录

| 顺序 | 主题 | 笔记与代码 |
| --- | --- | --- |
| 1 | C++ 入门：命名空间、输入输出、缺省参数、函数重载、引用、inline、nullptr | [CppOutset](CppOutset/README.md) |
| 2 | 类和对象：类的定义、构造与析构、运算符重载、初始化列表、static、友元、内部类等 | [Classes_And_Objects](Classes_And_Objects/README.md) |
| 3 | 日期类练习：日期运算、比较及输入输出 | [Date](Classes_And_Objects/Date/) |
| 4 | 内存管理：new/delete、动态数组、malloc/free、定位 new | [Memory_Management](Memory_Management/README.md) |
| 5 | 模板：函数模板、模板实参推导与显式实例化、函数模板与重载、类模板、模板参数种类与模板特化 | [Templates](Templates/README.md) |
| 6 | STL 与 string：容器、迭代器、反向迭代器、字符串操作、常用算法与 auto | [CPPString](CPPString/README.md) |
| 7 | STL 与 vector：动态数组、容量管理、插入删除、迭代器失效与扩容 | [Vector](Vector/README.md) |
| 8 | STL 与 list：双向链表、节点结构、头尾插入删除、splice/merge/sort/unique、迭代器稳定性 | [List](List/README.md) |
| 9 | 栈和队列（Stack & Queue）：`std::stack`、`std::queue` 基本操作与练习 | [Stack_queue](Stack_queue/README.md) |
| 10 | 优先级队列（Priority Queue）：`std::priority_queue` 初始化工程与练习 | [priority_queue](priority_queue/README.md) |
| 11 | 继承（Inheritance）：继承方式、访问控制、构造析构顺序、同名隐藏、虚函数与多态、菱形继承 | [Inherit](Inherit/README.md) |
| 12 | 多态（Polymorphism）：静态多态（重载、模板/Concepts、CRTP、variant）、动态多态、虚表原理与对比 | [ploymorphism](ploymorphism/README.md) |

## 目录结构

```text
Cplusplus-Learning/
├── README.md
├── CppOutset/
│   ├── README.md
│   ├── CMakeLists.txt
│   ├── main.cpp
│   ├── Outset.h
│   └── Outset.cpp
├── Classes_And_Objects/
│   ├── README.md
│   ├── main.cpp
│   ├── Object.h
│   ├── Object.cpp
│   ├── Date/
│   │   ├── Date.h
│   │   ├── Date.cpp
│   │   └── test.cpp
│   └── image/
│       └── img.png
├── Memory_Management/
│   ├── README.md
│   ├── CMakeLists.txt
│   ├── main.cpp
│   └── examples/
│       ├── 入门示例说明.md
│       ├── examples.h
│       ├── Student.h
│       ├── Student.cpp
│       ├── 01_new_delete.cpp
│       ├── 02_array.cpp
│       ├── 03_student.cpp
│       ├── 04_malloc_free.cpp
│       └── 05_placement_new.cpp
├── Templates/
│   ├── README.md
│   ├── main.cpp
│   └── .gitignore
├── CPPString/
│   ├── README.md
│   ├── CMakeLists.txt
│   └── main.cpp
├── Vector/
│   ├── README.md
│   ├── main.cpp
│   ├── .gitignore
│   └── example/
│       ├── Vector.h
│       └── Vector.cpp
├── List/
│   ├── README.md
│   ├── CMakeLists.txt
│   └── main.cpp
├── Stack_queue/
│   ├── README.md
│   ├── CMakeLists.txt
│   ├── main.cpp
│   └── src/
│       ├── stack.h
│       └── queue.h
├── priority_queue/
│   ├── README.md
│   ├── CMakeLists.txt
│   ├── main.cpp
│   └── .gitignore
├── Inherit/
│   ├── README.md
│   ├── CMakeLists.txt
│   ├── main.cpp
│   └── .gitignore
└── ploymorphism/
    ├── README.md
    ├── CMakeLists.txt
    ├── main.cpp
    ├── .gitignore
    └── examples/
        ├── examples.h
        ├── 01_static_polymorphism.cpp
        ├── 02_dynamic_polymorphism.cpp
        ├── 03_object_slicing.cpp
        └── 04_override_details.cpp
```

## 使用方式

克隆本仓库后，从上方学习目录进入对应章节阅读笔记和练习代码。

- `CppOutset` 保留原有 CMake 配置，要求 CMake 4.0 或更新版本，以及支持 C++20 的编译器。
- `Classes_And_Objects` 保留原有源码结构；`main.cpp` 是程序入口，`Date/test.cpp` 提供 `test()` 函数，没有独立的 `main()`。
- `Memory_Management` 包含内存管理笔记与 5 个简短的模块化示例，要求 CMake 3.20 或更新版本，以及支持 C++20 的编译器；学习顺序见[入门示例说明](Memory_Management/examples/入门示例说明.md)。
- `Templates` 包含模板笔记与示例代码，`main.cpp` 是程序入口，演示函数模板、模板实参推导、显式实例化与类模板（`namespace A` 中的 `Stack`）；该章沿用本地 IDE 工程习惯，`CMakeLists.txt`、`.idea/`、`cmake-build-*` 等本地生成的文件由该章 `.gitignore` 排除，需要构建时自行生成。
- `CPPString` 包含 STL、`std::string` 与 `auto` 笔记，`main.cpp` 是本章练习入口；要求 CMake 4.0 或更新版本，以及支持 C++20 的编译器。
- `Vector` 包含 `std::vector` 笔记与示例代码，`main.cpp` 是本章练习入口，演示构造、范围 for 与 `std::find`；该章同样沿用本地 IDE 工程习惯，`CMakeLists.txt`、`.idea/`、`cmake-build-*` 等本地生成的文件由该章 `.gitignore` 排除。正文完整示例用到 C++20 的 `std::erase_if`，需要支持 C++20 的编译器，按[该章 README](Vector/README.md#13-完整示例)中的命令行编译即可。
- `List` 包含 `std::list` 笔记，`main.cpp` 是本章练习入口，目前仅有头文件与空的 `main()`；提交时只保留 `main.cpp` 与 `CMakeLists.txt`，`.idea/`、`cmake-build-*` 等本地 IDE 与构建产物由仓库根目录 `.gitignore` 排除。
- `Stack_queue` 为栈和队列章节，包含容器适配器学习笔记、[src/stack.h](Stack_queue/src/stack.h) 与 [src/queue.h](Stack_queue/src/queue.h) 中的 `XY::stack` / `XY::queue` 适配器实现，以及 `main.cpp` 测试入口；要求 CMake 4.0 或更新版本，以及支持 C++20 的编译器，`.idea/`、`cmake-build-*` 等本地 IDE 与构建产物由仓库根目录 `.gitignore` 排除。
- `priority_queue` 为优先级队列章节，目前为初始工程骨架（`CMakeLists.txt`、`main.cpp` 与空 `README.md`）；要求 CMake 4.0 或更新版本，以及支持 C++20 的编译器，`.idea/`、`cmake-build-*` 等本地 IDE 与构建产物由章节与仓库根目录 `.gitignore` 排除。
- `Inherit` 为继承章节，包含继承核心知识点整理笔记与基础示例程序（`Animal` 与 `Dog` 演示公有继承、访问权限、构造析构顺序与虚函数多态）；要求 CMake 4.0 或更新版本，以及支持 C++20 的编译器，`.idea/`、`cmake-build-*` 等本地 IDE 与构建产物由章节与仓库根目录 `.gitignore` 排除。
- `ploymorphism` 为多态章节，包含静态多态、动态多态、虚函数重写细节（协变、隐藏、不加 `virtual`、基类 `private` 虚函数/NVI）、常见陷阱与 `vptr`/`vtable` 底层原理笔记，以及 `examples/` 下 4 个模块化示例程序；要求 CMake 4.0 或更新版本，以及支持 C++20 的编译器，`.idea/`、`cmake-build-*` 等本地 IDE 与构建产物由章节与仓库根目录 `.gitignore` 排除。
- 每个章节保留自己的 `.gitignore`；仓库根目录忽略常见的本地构建产物和 IDE 配置。

## 仓库来源与历史

本仓库通过 Git subtree 导入以下仓库的 `main` 分支，未压缩提交，保留原始提交、作者和时间：

| 导入目录 | 来源仓库 | 导入时的提交 |
| --- | --- | --- |
| `CppOutset/` | [WeiYue-Xi/CppOutset](https://github.com/WeiYue-Xi/CppOutset) | `c0df33c` |
| `Classes_And_Objects/` | [WeiYue-Xi/Classes_And_Objects](https://github.com/WeiYue-Xi/Classes_And_Objects) | `67c1e80` |

`Templates/`、`CPPString/`、`Vector/`、`List/`、`Stack_queue/`、`priority_queue/`、`Inherit/`、`ploymorphism/` 为后续直接在本仓库新增的章节，不经过 subtree 导入。

源码和笔记保留在各自目录，类和对象笔记中的图片使用仓库内的相对路径。历史提交中的路径仍为原仓库路径，可通过 `git log --all --graph --oneline` 查看完整的合并历史。
