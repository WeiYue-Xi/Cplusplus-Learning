#include <cstddef>
#include <iostream>
#include <map>
#include <queue>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

using Counts = std::map<std::string, int>;
using Entry = std::pair<std::string, int>;

// 频次越高越优先，同频时字典序较小的单词优先。
struct LowerPriority {
    bool operator()(const Entry& a, const Entry& b) const
    {
        if (a.second != b.second)
            return a.second < b.second;
        return a.first > b.first;
    }
};

std::vector<Entry> top_k(const Counts& counts, std::size_t k)
{
    std::priority_queue<Entry, std::vector<Entry>, LowerPriority>
        heap(counts.begin(), counts.end());
    std::vector<Entry> result;
    while (!heap.empty() && result.size() < k) {
        result.push_back(heap.top());
        heap.pop();
    }
    return result;
}

int main()
{
    std::istringstream input("pear apple pear plum apple pear plum");
    Counts counts;
    for (std::string word; input >> word; )
        ++counts[word]; // 新键对应的 int 从 0 开始。

    for (const auto& [word, n] : counts)
        std::cout << word << ' ' << n << '\n';

    const auto best = top_k(counts, 2);
    std::cout << "Top 2:\n";
    for (const auto& [word, n] : best)
        std::cout << word << ' ' << n << '\n';

    return best == std::vector<Entry>{{"pear", 3}, {"apple", 2}}
        && top_k(counts, 0).empty() && top_k(counts, 10).size() == 3
        ? 0 : 1;
}
