#include <iostream>
#include <algorithm>
#include <iterator>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX            // libstdc++ 已经定义过，重复定义会报警告
#define NOMINMAX            // 防止 windows.h 里的 min/max 宏干扰 std::min/std::max
#endif
#include <windows.h>        // 只在 Windows 下需要：SetConsoleOutputCP
#endif

#include "example/list.h"

using namespace std;

// Windows 控制台默认按 GBK(936) 解释字节，而源码和输出都是 UTF-8，
// 不切换代码页时中文就会显示成「绌鸿〃」这种乱码
static void setup_console_utf8()
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);    // 控制台输出改用 UTF-8
    SetConsoleCP(CP_UTF8);          // 控制台输入也改，保持一致
#endif
}

// 参数是 const 引用，函数里拿到的只能是 const_iterator：只读不改
template<class T>
void dump(const XiYue::list<T>& lt, const char* tag)
{
    cout << tag << ": ";
    for (typename XiYue::list<T>::const_iterator it = lt.begin(); it != lt.end(); ++it)
    {
        cout << *it << " ";
    }
    cout << "(" << std::distance(lt.begin(), lt.end()) << " 个)" << endl;
}

int main()
{
    setup_console_utf8();

    // ===== 1. 构造函数 =====
    XiYue::list<int> lt;
    cout << "1. 空表 begin() == end(): " << (lt.begin() == lt.end() ? "true" : "false") << endl;

    // ===== 2. 尾插 push_back =====
    lt.push_back(2);
    lt.push_back(3);
    dump(lt, "2. push_back 2 3 之后");

    // ===== 3. 头插 push_front =====
    lt.push_front(1);
    lt.push_front(0);
    dump(lt, "3. push_front 1 0 之后");

    // ===== 4. 遍历：begin/end 与迭代器 =====
    cout << "4. 正向遍历: ";
    for (XiYue::list<int>::iterator it = lt.begin(); it != lt.end(); ++it)
    {
        cout << *it << " ";
    }
    cout << endl;

    cout << "   反向遍历: ";          // end() 是哨兵位，先 -- 才落到尾元素
    for (XiYue::list<int>::iterator it = lt.end(); it != lt.begin();)
    {
        --it;
        cout << *it << " ";
    }
    cout << endl;

    cout << "   范围for: ";
    for (int x : lt)
    {
        cout << x << " ";
    }
    cout << endl;

    // ===== 5. 修改元素：只有非 const 迭代器能做 =====
    for (XiYue::list<int>::iterator it = lt.begin(); it != lt.end(); ++it)
    {
        *it *= 10;
    }
    dump(lt, "5. 每个元素 *= 10 之后");

    // ===== 6. const 对象只能拿到 const_iterator =====
    const XiYue::list<int>& clt = lt;
    XiYue::list<int>::const_iterator cit = clt.begin();
    XiYue::list<int>::const_iterator last = clt.end();
    --last;
    cout << "6. const_iterator 首元素 " << *cit << "，尾元素 " << *last << endl;

    // ===== 7. insert：头、中间、尾 =====
    {
        XiYue::list<int> a;
        a.push_back(2);
        a.push_back(3);

        a.insert(a.begin(), 1);            // 插在第一个元素之前
        XiYue::list<int>::iterator beforeTail = a.end();
        --beforeTail;
        a.insert(beforeTail, 25);          // 插在尾元素之前
        a.insert(a.end(), 4);              // 插在 end() 之前 = 尾插
        dump(a, "7. insert 1 / 25 / 4 之后");
    }

    // ===== 8. erase：删头、中间、尾，返回值是下一位置 =====
    {
        XiYue::list<int> a;
        for (int i = 1; i <= 5; ++i)
        {
            a.push_back(i);                // 1 2 3 4 5
        }

        XiYue::list<int>::iterator it = a.begin();
        it = a.erase(it);                  // 删 1
        cout << "8. erase 头元素，返回的位置上是 " << *it << endl;

        it = a.begin();
        ++it;
        it = a.erase(it);                  // 删 3
        cout << "   erase 中间元素，返回的位置上是 " << *it << endl;

        it = a.end();
        --it;
        it = a.erase(it);                  // 删 5
        cout << "   erase 尾元素，返回 == end(): " << (it == a.end() ? "true" : "false") << endl;
        dump(a, "   删完剩下");
    }

    // ===== 9. 边遍历边删除：erase 的经典用法 =====
    {
        XiYue::list<int> a;
        for (int i = 1; i <= 8; ++i)
        {
            a.push_back(i);
        }
        for (XiYue::list<int>::iterator it = a.begin(); it != a.end();)
        {
            if (*it % 2 == 0)
            {
                it = a.erase(it);          // 接住返回值，不能再 ++it
            }
            else
            {
                ++it;
            }
        }
        dump(a, "9. 删除所有偶数后");
    }

    // ===== 10. 头删尾删 pop_front / pop_back =====
    {
        XiYue::list<int> a;
        for (int i = 1; i <= 4; ++i)
        {
            a.push_back(i);
        }
        a.pop_front();
        dump(a, "10. pop_front 一次");
        a.pop_back();
        dump(a, "    pop_back 一次");

        a.pop_front();
        a.pop_back();
        dump(a, "    再各删一次");
        cout << "    删空后 begin() == end(): " << (a.begin() == a.end() ? "true" : "false") << endl;
    }

    // ===== 11. clear：清空后对象还能继续用 =====
    {
        XiYue::list<int> a;
        for (int i = 0; i < 5; ++i)
        {
            a.push_back(i);
        }
        a.clear();
        dump(a, "11. clear 之后");
        a.push_back(100);
        a.push_front(200);
        dump(a, "    clear 后重新插入");
    }

    // ===== 12. 与标准算法配合 =====
    XiYue::list<int>::iterator pos = std::find(lt.begin(), lt.end(), 20);
    if (pos != lt.end())
    {
        cout << "12. find(20) 命中，值是 " << *pos << endl;
    }
    cout << "    distance = " << std::distance(clt.begin(), clt.end()) << endl;

    std::reverse(lt.begin(), lt.end());    // 只要求双向迭代器
    dump(lt, "    reverse 之后");

    // ===== 13. 元素是类类型：operator-> =====
    {
        XiYue::list<string> names;
        names.push_back("list");
        names.push_front("XiYue");
        names.insert(names.end(), "end");

        cout << "13. 遍历时用 it->: ";
        for (XiYue::list<string>::iterator it = names.begin(); it != names.end(); ++it)
        {
            cout << it->size() << ":" << *it << " ";
        }
        cout << endl;
        dump(names, "    string 表");
    }

    // ===== 14. 析构：离开作用域自动释放所有节点 =====
    {
        XiYue::list<int> tmp;
        for (int i = 0; i < 5; ++i)
        {
            tmp.push_back(i);
        }
        cout << "14. 局部表有 " << std::distance(tmp.begin(), tmp.end()) << " 个元素，即将离开作用域" << endl;
    }
    cout << "    局部表已析构" << endl;

    return 0;
}
