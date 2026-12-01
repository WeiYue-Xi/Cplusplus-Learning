//
// Created by HY on 2026/12/1.
//

#ifndef STACK_QUEUE_QUEUE_H
#define STACK_QUEUE_QUEUE_H

#include <cstddef>
#include <deque>

namespace XY
{
    template <class T, class Container = std::deque<T>>
    class queue
    {
    public:
        void push(const T& x)
        {
            _con.push_back(x);
        }

        void pop()
        {
            _con.pop_front();
        }

        T& front()
        {
            return _con.front();
        }

        const T& front() const
        {
            return _con.front();
        }

        T& back()
        {
            return _con.back();
        }

        const T& back() const
        {
            return _con.back();
        }

        bool empty() const
        {
            return _con.empty();
        }

        std::size_t size() const
        {
            return _con.size();
        }

    private:
        Container _con;
    };
}

#endif //STACK_QUEUE_QUEUE_H
