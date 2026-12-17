#include <iostream>
#include <map>

using namespace std;

int main()
{
    map<string,string> dict = {{"crop","粮食"},{"stoke","抚摸"},{"screen","屏幕"}};
    dict.insert({"computer","电脑"});
    dict["smartphone"] = "智能手机";

    auto it = dict.begin();
    while (it != dict.end())
    {
        cout << it -> first << " " << it -> second << endl;
        ++it;
    }


    return 0;
}