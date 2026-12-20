#include "src/AVLTree.h"
#include <iostream>

int main()
{
    // 右单旋（LL型）：30 -> 20 -> 10
    AVLTree<int, int> t1;
    t1.Insert({30, 30});
    t1.Insert({20, 20});
    t1.Insert({10, 10});
    t1.InOrder();
    std::cout << "t1 balance: " << t1.IsBalanceTree() << std::endl;

    // 左单旋（RR型）：10 -> 20 -> 30
    AVLTree<int, int> t2;
    t2.Insert({10, 10});
    t2.Insert({20, 20});
    t2.Insert({30, 30});
    t2.InOrder();
    std::cout << "t2 balance: " << t2.IsBalanceTree() << std::endl;

    return 0;
}
