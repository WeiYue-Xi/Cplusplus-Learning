#include <iostream>
#include <map>
#include <string>
#include <vector>

int main()
{
    std::multimap<int, std::string> courses;
    courses.emplace(101, "C++");
    courses.emplace(102, "Math");
    courses.emplace(101, "Algorithms");
    courses.emplace(101, "Databases");

    const auto [first, last] = courses.equal_range(101);
    std::vector<std::string> names;
    for (auto it = first; it != last; ++it) {
        std::cout << it->first << ' ' << it->second << '\n';
        names.push_back(it->second);
    }

    // 只退一门指定课程，保留同一学生的其他选课。
    for (auto it = first; it != last; ++it) {
        if (it->second == "Algorithms") {
            courses.erase(it);
            break;
        }
    }
    const auto removed = courses.erase(101);
    std::cout << "Other courses removed: " << removed << '\n';
    return names == std::vector<std::string>{"C++", "Algorithms", "Databases"}
        && removed == 2 && courses.size() == 1 && courses.contains(102) ? 0 : 1;
}
