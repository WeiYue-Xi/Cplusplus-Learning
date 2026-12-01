//
// Created by HY on 2026/12/1.
//

#ifndef STACK_QUEUE_STACK_H
#define STACK_QUEUE_STACK_H

#include <cstddef>
#include <deque>

namespace XY
{
    template <class T, class Container = std::deque<T>>
    class stack
    {
    public:
        void push(const T& x)
        {
            _con.push_back(x);
        }

        void pop()
        {
            _con.pop_back();
        }

        T& top()
        {
            return _con.back();
        }

        const T& top() const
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

#endif //STACK_QUEUE_STACK_H
