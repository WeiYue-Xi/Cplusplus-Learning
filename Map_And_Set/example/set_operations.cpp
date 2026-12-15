#include <algorithm>
#include <iostream>
#include <iterator>
#include <set>
#include <vector>

void print(const char* label, const auto& values)
{
    std::cout << label;
    for (int value : values)
        std::cout << ' ' << value;
    std::cout << '\n';
}

int main()
{
    const std::set<int> a{3, 1, 3, 5};
    const std::set<int> b{2, 3, 5, 7};
    std::vector<int> common, combined, only_a;

    // 两个输入区间都已按同一规则排序。
    std::set_intersection(a.begin(), a.end(), b.begin(), b.end(),
                          std::back_inserter(common));
    std::set_union(a.begin(), a.end(), b.begin(), b.end(),
                   std::back_inserter(combined));
    std::set_difference(a.begin(), a.end(), b.begin(), b.end(),
                        std::back_inserter(only_a));

    print("A:", a);
    print("A & B:", common);
    print("A | B:", combined);
    print("A - B:", only_a);

    return a.size() == 3 && common == std::vector{3, 5}
        && combined == std::vector{1, 2, 3, 5, 7} && only_a == std::vector{1}
        ? 0 : 1;
}
