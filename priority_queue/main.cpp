#include <iostream>
#include <vector>

#include "priority_queue.h"


int main()
{
    std::vector<int> v = {1, 54, 23, 68, 43, 658};

    // 1) 不传比较器，默认用 XY::less 仿函数 -> 大顶堆
    XY::priority_queue<int> p1(v.begin(), v.end());
    p1.push(5);
    p1.push(2);
    p1.push(90);
    p1.push(43);
    p1.push(1);

    std::cout << "大顶堆（默认 XY::less）: ";
    while (!p1.empty())
    {
        std::cout << p1.top() << " ";
        p1.pop();
    }
    std::cout << std::endl;

    // 2) 第三个模板参数传 XY::greater 仿函数 -> 小顶堆
    XY::priority_queue<int, std::vector<int>, XY::greater<int>> p2(v.begin(), v.end());
    p2.push(5);
    p2.push(2);

    std::cout << "小顶堆（XY::greater）: ";
    while (!p2.empty())
    {
        std::cout << p2.top() << " ";
        p2.pop();
    }
    std::cout << std::endl;

    return 0;
}
