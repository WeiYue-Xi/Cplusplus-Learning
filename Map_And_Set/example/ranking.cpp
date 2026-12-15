#include <iostream>
#include <set>
#include <vector>

struct Student {
    int id;
    int score;
};

struct Rank {
    bool operator()(const Student& a, const Student& b) const
    {
        if (a.score != b.score)
            return a.score > b.score;
        return a.id < b.id;
    }
};

int main()
{
    std::set<Student, Rank> students{{2, 95}, {3, 98}, {1, 95}};
    const auto [it, inserted] = students.insert({2, 95});
    std::vector<int> ids;
    for (const auto& [id, score] : students) {
        std::cout << id << ' ' << score << '\n';
        ids.push_back(id);
    }

    return !inserted && it->id == 2 && ids == std::vector{3, 1, 2} ? 0 : 1;
}
