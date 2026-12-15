#include <iostream>
#include <map>
#include <string>
#include <utility>

using Scores = std::map<std::string, int>;

bool rename_key(Scores& scores, const std::string& old_key, std::string new_key)
{
    auto node = scores.extract(old_key);
    if (node.empty())
        return false;

    node.key().swap(new_key); // new_key 暂存原键，用于冲突时恢复。
    auto result = scores.insert(std::move(node));
    if (result.inserted)
        return true;

    // 插入失败后，节点由 result.node 持有。
    result.node.key().swap(new_key);
    scores.insert(std::move(result.node));
    return false;
}

int main()
{
    Scores scores{{"alice", 90}, {"bob", 85}};
    const auto original = scores;
    if (rename_key(scores, "alice", "bob") || scores != original)
        return 1;
    std::cout << "Conflict: both scores preserved\n";

    if (rename_key(scores, "unknown", "carol") || scores != original)
        return 1;
    if (!rename_key(scores, "alice", "carol"))
        return 1;
    for (const auto& [name, score] : scores)
        std::cout << name << ' ' << score << '\n';

    return scores == Scores{{"bob", 85}, {"carol", 90}} ? 0 : 1;
}
