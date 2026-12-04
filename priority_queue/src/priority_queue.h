//
// Created by HY on 2026/12/2.
//

#ifndef PRIORITY_QUEUE_PRIORITY_QUEUE_H
#define PRIORITY_QUEUE_PRIORITY_QUEUE_H

#include <cstddef>
#include <initializer_list>
#include <type_traits>
#include <utility>
#include <vector>

namespace XY
{
    // 仿函数（函数对象）：重载了 operator() 的类，实例可以像函数一样被调用。
    // 相比函数指针，它有三个好处：
    //   1) 调用能被内联，没有间接跳转开销；
    //   2) 可以携带成员变量（比较策略、阈值等状态）；
    //   3) 每个仿函数是一种独立的类型，可以参与模板特化与重载决议。
    // 这里自己实现 less / greater，替代 std::less / std::greater 充当默认比较器，
    // 这样整个头文件不再依赖 <functional>。
    template<class T>
    struct less
    {
        bool operator()(const T& x, const T& y) const { return x < y; }
    };

    template<class T>
    struct greater
    {
        bool operator()(const T& x, const T& y) const { return x > y; }
    };

    // 仿 std::priority_queue 的堆适配器。
    //   T         元素类型
    //   Container 底层容器，需支持随机访问、front()、push_back()、pop_back()
    //   Compare   比较器（仿函数），comp(a, b) == true 表示 a 的优先级低于 b
    //             默认 XY::less   -> 大顶堆；传 XY::greater -> 小顶堆
    template<class T, class Container = std::vector<T>, class Compare = less<T>>
    class priority_queue
    {
    public:
        // 成员类型：名字与 libstdc++ 中 std::priority_queue 保持一致，
        // 这样泛型代码里写的 typename PQ::container_type 之类可以原样通用。
        // 用 using 别名声明：依赖名里的 typename 落在右侧，比 typedef 好读。
        using value_type      = typename Container::value_type;
        using reference       = typename Container::reference;
        using const_reference = typename Container::const_reference;
        using size_type       = typename Container::size_type;
        using container_type  = Container;
        using value_compare   = Compare;   // DR 2684：标准也补了这个比较器类型

        priority_queue() = default;

        explicit priority_queue(const Compare& comp) : _comp(comp) {}

        // 用已有容器构造，构造时整体堆化
        explicit priority_queue(const Container& con, const Compare& comp = Compare())
            : _con(con), _comp(comp)
        {
            make_heap();
        }

        priority_queue(std::initializer_list<value_type> il, const Compare& comp = Compare())
            : _con(il), _comp(comp)
        {
            make_heap();
        }

        // 区间构造，构造时整体堆化
        template<class InputIt>
        priority_queue(InputIt first, InputIt last, const Compare& comp = Compare())
            : _con(first, last), _comp(comp)
        {
            make_heap();
        }

        bool empty() const noexcept { return _con.empty(); }

        size_type size() const noexcept { return _con.size(); }

        // 前置条件：!empty()
        const_reference top() const { return _con.front(); }

        void push(const value_type& x)
        {
            _con.push_back(x);
            adjust_up(_con.size() - 1);            // 末尾元素上浮
        }

        void push(value_type&& x)
        {
            _con.push_back(std::move(x));
            adjust_up(_con.size() - 1);
        }

        // 前置条件：!empty()
        void pop()
        {
            std::swap(_con.front(), _con.back());
            _con.pop_back();
            adjust_down(0);
        }

        void clear() noexcept { _con.clear(); }

        // 交换两个堆。这里直接限定调用 std::swap；
        // 若将来把 Container / Compare 换成自带更高效 swap 特化的自定义类型，
        // 需要改用 ADL 两步法才能命中它们的重载，否则会绕过去。
        void swap(priority_queue& other)
            noexcept(std::is_nothrow_swappable_v<container_type> &&
                     std::is_nothrow_swappable_v<value_compare>)
        {
            std::swap(_con, other._con);
            std::swap(_comp, other._comp);
        }

        friend void swap(priority_queue& lhs, priority_queue& rhs)
            noexcept(noexcept(lhs.swap(rhs)))
        {
            lhs.swap(rhs);
        }

    private:
        // 上浮：新元素一路和父节点比较，直到父节点优先级不低于它
        void adjust_up(size_type child)
        {
            while (child > 0)
            {
                const size_type parent = (child - 1) / 2;
                if (_comp(_con[parent], _con[child]))
                {
                    std::swap(_con[parent], _con[child]);
                    child = parent;
                }
                else
                {
                    break;
                }
            }
        }

        // 下沉：与优先级更高的孩子比较，直到两个孩子的优先级都不高于它
        void adjust_down(size_type parent)
        {
            const size_type n = _con.size();
            size_type child = parent * 2 + 1;
            while (child < n)
            {
                if (child + 1 < n && _comp(_con[child], _con[child + 1]))
                    ++child;                       // 选出优先级更高的孩子
                if (_comp(_con[parent], _con[child]))
                {
                    std::swap(_con[parent], _con[child]);
                    parent = child;
                    child = parent * 2 + 1;
                }
                else
                {
                    break;
                }
            }
        }

        // 建堆：从最后一个非叶子结点起依次下沉，复杂度 O(n)
        void make_heap()
        {
            const size_type n = _con.size();   // size() 只取一次，不在循环里反复调用
            if (n < 2)
                return;
            for (size_type parent = (n - 2) / 2 + 1; parent-- > 0; )
                adjust_down(parent);
        }

        Container _con{};
        Compare   _comp{};
    };
}

#endif //PRIORITY_QUEUE_PRIORITY_QUEUE_H
