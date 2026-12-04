#include <cassert>
#include <deque>
#include <functional>
#include <iostream>
#include <queue>
#include <string>
#include <vector>

#include "src/priority_queue.h"

using namespace std;
int main()
{
    std::priority_queue<int,vector<int>,greater<int>> pq;
    pq.push(5);
    pq.push(1);
    pq.push(9);
    pq.push(3);
    pq.push(4);
    while (!pq.empty())
    {
        cout << pq.top() << " ";
        pq.pop();
    }
    cout <<endl;
    return 0;
}
