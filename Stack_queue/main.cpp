#include <iostream>
#include <stack>

int main()
{
    std::stack<int> s1;
    s1.push(1);
    s1.push(3);
    s1.push(2);
    s1.push(4);

    while (!s1.empty())
    {
        std::cout << s1.top() << " ";
        s1.pop(); 
    }
    return 0;
}