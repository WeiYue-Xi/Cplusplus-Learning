#include <iostream>
#include "example/BinarySearchTree.h"

void TestBST()
{
    BST<int> tree;
    int keys[] = {50, 30, 70, 20, 40, 60, 80, 65};
    for (int key : keys)
    {
        tree.Insert(key);
    }

    std::cout << "中序遍历：";
    tree.InOrder();
    std::cout << '\n';

    std::cout << std::boolalpha;
    std::cout << "查找 40：" << tree.Find(40) << '\n';
    std::cout << "查找 35：" << tree.Find(35) << '\n';
    std::cout << "重复插入 40：" << tree.Insert(40) << '\n';

    // 20 是叶子，删除它后 30 只剩右孩子，根节点 50 仍有两个孩子。
    int toDelete[] = {20, 30, 50};
    for (int key : toDelete)
    {
        tree.Erase(key);
        std::cout << "删除 " << key << " 后：";
        tree.InOrder();
        std::cout << '\n';
    }
}

int main()
{
    TestBST();
    return 0;
}
