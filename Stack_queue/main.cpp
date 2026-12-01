#include <iostream>
#include <list>
#include <vector>

#include "src/queue.h"
#include "src/stack.h"

int main()
{
    XY::stack<int> s1;
    s1.push(1);
    s1.push(3);
    s1.push(2);
    s1.push(4);

    std::cout << "stack: ";
    while (!s1.empty())
    {
        std::cout << s1.top() << " ";
        s1.pop();
    }
    std::cout << "\n";

    XY::stack<int, std::vector<int>> s2;
    s2.push(10);
    s2.push(20);
    std::cout << "stack(vector) top: " << s2.top() << ", size: " << s2.size() << "\n";

    XY::queue<int> q1;
    q1.push(1);
    q1.push(2);
    q1.push(3);

    std::cout << "queue: ";
    while (!q1.empty())
    {
        std::cout << q1.front() << " ";
        q1.pop();
    }
    std::cout << "\n";

    XY::queue<int, std::list<int>> q2;
    q2.push(100);
    q2.push(200);
    std::cout << "queue(list) front: " << q2.front() << ", back: " << q2.back() << "\n";

    return 0;
}
