//
// Created by HY on 2026/11/11.
//

#ifndef LIST_LIST_H
#define LIST_LIST_H
#include <cstddef>      // std::ptrdiff_t
#include <iterator>     // std::bidirectional_iterator_tag
#include <memory>       // std::addressof

namespace XiYue
{
    template<class T>
    struct list_node
    {
        T _data;
        list_node<T>* _next;
        list_node<T>* _prev;

        list_node(const T& x = T())
            :_data(x)
            ,_next(nullptr)
            ,_prev(nullptr)
        {}
    };

    // 一个模板生成两种迭代器，区别只在 Ref 和 Ptr 两个参数：
    //   Ref = T&,       Ptr = T*        → iterator        可读可写
    //   Ref = const T&, Ptr = const T*  → const_iterator  只读
    // 两种迭代器的移动方式完全一样，所以不必写两份重复代码。
    template<class T, class Ref, class Ptr>
    struct _list_iterator
    {
        typedef list_node<T> Node;
        typedef _list_iterator<T, Ref, Ptr> Self;   // 自身类型，下面会反复用到

        // 给标准算法看的类型信息；先理解下面的操作，再回来看这里。
        typedef std::bidirectional_iterator_tag iterator_category;
        typedef T value_type;           // 注意：永远是 T，不带 const
        typedef std::ptrdiff_t difference_type;
        typedef Ptr pointer;            // 决定 it-> 返回什么指针
        typedef Ref reference;          // 决定 *it 能不能被赋值

        Node* _node; // 当前所在的节点

        _list_iterator(Node* node = nullptr)
            :_node(node)
        {}

        // *it：取出当前元素。
        // Ref 是 T& 时返回可写引用，*it = 10 能改原元素；
        // Ref 是 const T& 时返回只读引用，*it = 10 直接编译报错。
        // 末尾的 const 只表示这个操作不会改变迭代器的位置。
        Ref operator*() const
        {
            return _node -> _data;
        }

        // it->member：返回当前元素的地址，再由指针访问它的成员。
        // 用 std::addressof 而不是 &，可以避开元素类型重载了 operator& 的情况。
        Ptr operator->() const
        {
            return std::addressof(_node -> _data);
        }

        // ++it：先走到下一个节点，再返回移动后的迭代器本身。
        // this 指向迭代器对象，*this 就是这个迭代器本身，不是节点里的元素。
        Self& operator++()
        {
            _node = _node -> _next;
            return *this;
        }

        // it++：保存旧位置，移动自己，返回旧位置的副本。
        // int 是区分前置和后置写法的占位参数，不代表移动的步数。
        Self operator++(int)
        {
            Self old = *this;
            ++(*this);
            return old;
        }

        // --it：走到前一个节点，返回移动后的自己。
        Self& operator--()
        {
            _node = _node -> _prev;
            return *this;
        }

        // it--：向前走，但返回移动之前的副本。
        Self operator--(int)
        {
            Self old = *this;
            --(*this);
            return old;
        }

        // 比较的是节点位置，不是元素的值。
        bool operator==(const Self& it) const
        {
            return _node == it._node;
        }

        bool operator!=(const Self& it) const
        {
            return _node != it._node;
        }
    };

    template<class T>
    class list
    {
        typedef list_node<T> Node;
    private:
        Node* _head;

    public:
        // 同一个模板，换两个类型参数就得到两种迭代器
        typedef _list_iterator<T, T&, T*> iterator;                 // 可读可写
        typedef _list_iterator<T, const T&, const T*> const_iterator; // 只读

        list()
        {
            _head = new Node;
            _head -> _next = _head;
            _head -> _prev = _head;
        }

        // 析构：用迭代器从头走到尾，逐个释放节点，最后释放哨兵自己
        ~list()
        {
            iterator it = begin();
            while (it != end())
            {
                iterator next = it;     // 先存好下一个位置
                ++next;                 // ++ 只改 _node，不会碰要被删的节点
                delete it._node;         // 释放当前节点
                it = next;              // 迭代器前进：此时它已经不是悬空的了
            }
            delete _head;
            _head = nullptr;
        }

        // 第一个元素的位置：哨兵位的下一个
        iterator begin()
        {
            return iterator(_head -> _next);
        }

        // 最后一个元素的下一位置：哨兵位本身，不能解引用
        // 空链表时 begin() == end()，循环直接不进入
        iterator end()
        {
            return iterator(_head);
        }

        // const 对象只能拿到 const_iterator：遍历照常，但改不了元素
        const_iterator begin() const
        {
            return const_iterator(_head -> _next);
        }

        const_iterator end() const
        {
            return const_iterator(_head);
        }

        void push_back(const T& x)
        {
            Node* newNode = new Node(x);
            Node* tail = _head -> _prev;

            tail -> _next = newNode;

            newNode -> _prev = tail;
            newNode -> _next = _head;

            _head -> _prev = newNode;
        }

        // 在 pos 位置之前插入 x，返回指向新元素的迭代器。
        // pos 可以传 end()，表示插到末尾；空表时 begin() 就等于 end()。
        iterator insert(iterator pos, const T& x)
        {
            Node* cur = pos._node;          // 插入位置上的节点
            Node* prev = cur -> _prev;      // 它的前一个节点
            Node* newNode = new Node(x);    // 新节点先把自己的两个指针接好

            newNode -> _prev = prev;
            newNode -> _next = cur;
            prev -> _next = newNode;        // 再让左右两个节点指向新节点
            cur -> _prev = newNode;

            return iterator(newNode);       // 返回新元素的位置
        }

        // 删除 pos 位置上的元素，返回它后面那个位置；pos 不能是 end()
        iterator erase(iterator pos)
        {
            Node* cur = pos._node;
            Node* prev = cur -> _prev;
            Node* next = cur -> _next;      // 先记住下一个节点

            prev -> _next = next;           // 前后两个节点跨过 cur 直接相连
            next -> _prev = prev;
            delete cur;                     // 最后才释放 cur：顺序反了就取不到 next 了

            return iterator(next);          // 返回被删元素的下一位置
        }


    };
}

#endif //LIST_LIST_H
