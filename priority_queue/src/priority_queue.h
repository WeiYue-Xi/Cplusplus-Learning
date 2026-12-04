//
// Created by HY on 2026/12/2.
//

#ifndef PRIORITY_QUEUE_PRIORITY_QUEUE_H
#define PRIORITY_QUEUE_PRIORITY_QUEUE_H

#include <cstddef>
#include <utility>
#include <vector>


namespace XY
{
    template<class T,class Container = std::vector<T>>
    class priority_queue
    {
    private:
        Container _con;

    public:
        void adjust_up(int child)
        {
            int parent = (child - 1) / 2;
            while (child > 0)
            {
                if (_con[child] > _con[parent])
                {
                    std::swap(_con[child],_con[parent]);
                    child = parent;
                    parent = (child - 1) / 2;
                }else
                {
                    break;
                }
            }
        }
        void push(const T& x)
        {
            _con.push_back(x);

        }
        void pop();
        const T& top();
    };
}

#endif //PRIORITY_QUEUE_PRIORITY_QUEUE_H
