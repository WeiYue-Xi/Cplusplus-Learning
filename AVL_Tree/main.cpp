#include "src/AVLTree.h"
#include <iostream>

void TestAVLTreeArray(const int* a, int n, const char* name)
{
    AVLTree<int, int> t;
    for (int i = 0; i < n; ++i)
    {
        t.Insert({a[i], a[i]});
    }

    std::cout << "[" << name << "] InOrder: ";
    t.InOrder();
    std::cout << "Size: " << t.Size()
              << ", Height: " << t.Height()
              << ", IsBalanceTree: " << t.IsBalanceTree() << std::endl;
}

int main()
{
    // 1. 四种旋转基础数组测试（LL / RR / LR / RL）
    int ll[] = {30, 20, 10};
    int rr[] = {10, 20, 30};
    int lr[] = {30, 10, 20};
    int rl[] = {10, 30, 20};

    TestAVLTreeArray(ll, sizeof(ll) / sizeof(ll[0]), "LL");
    TestAVLTreeArray(rr, sizeof(rr) / sizeof(rr[0]), "RR");
    TestAVLTreeArray(lr, sizeof(lr) / sizeof(lr[0]), "LR");
    TestAVLTreeArray(rl, sizeof(rl) / sizeof(rl[0]), "RL");

    // 2. 常规数组与含双旋场景的数组测试
    int a1[] = {16, 3, 7, 11, 9, 26, 18, 14, 15};
    int a2[] = {4, 2, 6, 1, 3, 5, 15, 7, 16, 14};

    TestAVLTreeArray(a1, sizeof(a1) / sizeof(a1[0]), "Normal");
    TestAVLTreeArray(a2, sizeof(a2) / sizeof(a2[0]), "DoubleRotate");

    return 0;
}
