#include <functional>
#include <iostream>
#include <iterator>
#include <optional>
#include <set>

std::optional<int> predecessor(const std::multiset<int>& s, int x)
{
    auto it = s.lower_bound(x);
    if (it == s.begin())
        return std::nullopt;
    return *std::prev(it);
}

std::optional<int> successor(const std::multiset<int>& s, int x)
{
    auto it = s.upper_bound(x);
    if (it == s.end())
        return std::nullopt;
    return *it;
}

void erase_closed(std::multiset<int>& s, int lo, int hi)
{
    if (lo <= hi)
        s.erase(s.lower_bound(lo), s.upper_bound(hi));
}

int main()
{
    std::multiset<int> s{1, 3, 3, 5, 7};
    const auto left = predecessor(s, 3);
    const auto right = successor(s, 3);
    if (!left || !right || predecessor(s, 1) || successor(s, 7))
        return 1;
    std::cout << "Neighbors of 3: " << *left << ' ' << *right << '\n';

    erase_closed(s, 5, 3); // 反向区间不删除任何元素。
    if (s.size() != 5)
        return 1;
    erase_closed(s, 3, 5);
    std::cout << "After erasing [3, 5]:";
    for (int x : s)
        std::cout << ' ' << x;
    std::cout << '\n';

    const std::set<int, std::greater<int>> desc{9, 7, 5};
    const auto lo = desc.lower_bound(7);
    const auto hi = desc.upper_bound(7);
    if (lo == desc.end() || hi == desc.end())
        return 1;
    std::cout << "Descending bounds: " << *lo << ' ' << *hi << '\n';
    return s == std::multiset{1, 7} && *left == 1 && *right == 5
        && *lo == 7 && *hi == 5 ? 0 : 1;
}
