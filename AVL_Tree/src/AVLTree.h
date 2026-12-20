//
// Created by HY on 2026/12/18.
//

#ifndef AVL_TREE_AVLTREE_H
#define AVL_TREE_AVLTREE_H

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <utility>

template <class K, class V>
struct AVLTreeNode {
    // 需要 _parent 指针，用于插入/删除后沿祖先路径向上更新平衡因子
    std::pair<K, V> _kv;
    AVLTreeNode<K, V>* _left;
    AVLTreeNode<K, V>* _right;
    AVLTreeNode<K, V>* _parent;
    int _bf; // balance factor = 右子树高度 - 左子树高度

    explicit AVLTreeNode(const std::pair<K, V>& kv)
        : _kv(kv)
        , _left(nullptr)
        , _right(nullptr)
        , _parent(nullptr)
        , _bf(0)
    {}
};

template <class K, class V>
class AVLTree {
    typedef AVLTreeNode<K, V> Node;

public:
    AVLTree() = default;

    AVLTree(const AVLTree<K, V>& other) {
        _root = _Copy(other._root, nullptr);
    }

    AVLTree<K, V>& operator=(AVLTree<K, V> other) {
        std::swap(_root, other._root);
        return *this;
    }

    ~AVLTree() {
        _Destroy(_root);
        _root = nullptr;
    }

    bool Insert(const std::pair<K, V>& kv) {
        if (_root == nullptr) {
            _root = new Node(kv);
            return true;
        }

        // 1. 按二叉搜索树规则查找插入位置
        Node* parent = nullptr;
        Node* cur = _root;
        while (cur) {
            if (cur->_kv.first < kv.first) {
                parent = cur;
                cur = cur->_right;
            } else if (cur->_kv.first > kv.first) {
                parent = cur;
                cur = cur->_left;
            } else {
                return false; // 不允许插入重复键
            }
        }

        // 2. 插入新结点并维护 _parent 指针
        cur = new Node(kv);
        if (parent->_kv.first < kv.first) {
            parent->_right = cur;
        } else {
            parent->_left = cur;
        }
        cur->_parent = parent;

        // 3. 沿 _parent 指针向上更新平衡因子
        while (parent) {
            if (cur == parent->_left) {
                parent->_bf--;
            } else {
                parent->_bf++;
            }

            if (parent->_bf == 0) {
                // 矮侧补齐，子树总高度不变，停止回溯
                break;
            } else if (parent->_bf == 1 || parent->_bf == -1) {
                // 子树总高度加 1，继续向上更新
                cur = parent;
                parent = parent->_parent;
            } else if (parent->_bf == 2 || parent->_bf == -2) {
                // 不平衡，根据 parent 与 cur 的平衡因子选择对应旋转
                if (parent->_bf == 2 && cur->_bf == 1) {
                    RotateL(parent);
                } else if (parent->_bf == -2 && cur->_bf == -1) {
                    RotateR(parent);
                } else if (parent->_bf == -2 && cur->_bf == 1) {
                    RotateLR(parent);
                } else if (parent->_bf == 2 && cur->_bf == -1) {
                    RotateRL(parent);
                } else {
                    assert(false);
                }
                // 旋转后子树高度恢复为插入前高度，停止回溯
                break;
            } else {
                assert(false);
            }
        }

        return true;
    }

    bool Erase(const K& key) {
        // 1. 按 BST 规则查找待删结点
        Node* cur = _root;
        while (cur) {
            if (cur->_kv.first < key) {
                cur = cur->_right;
            } else if (cur->_kv.first > key) {
                cur = cur->_left;
            } else {
                break;
            }
        }
        if (cur == nullptr) {
            return false;
        }

        // 2. 双孩子结点用中序后继替换，转化为至多单孩子删除
        if (cur->_left && cur->_right) {
            Node* minRight = cur->_right;
            while (minRight->_left) {
                minRight = minRight->_left;
            }
            cur->_kv = minRight->_kv;
            cur = minRight;
        }

        // 3. 摘除 cur
        Node* child = cur->_left ? cur->_left : cur->_right;
        Node* parent = cur->_parent;

        if (parent == nullptr) {
            _root = child;
            if (child) {
                child->_parent = nullptr;
            }
            delete cur;
            return true;
        }

        // 先记录被删结点在父结点的哪一侧，防止 child == nullptr 时后续无法判断
        bool fromLeft = (cur == parent->_left);
        if (fromLeft) {
            parent->_left = child;
        } else {
            parent->_right = child;
        }
        if (child) {
            child->_parent = parent;
        }
        delete cur;

        // 4. 沿祖先路径回溯更新平衡因子
        while (parent) {
            if (fromLeft) {
                parent->_bf++;
            } else {
                parent->_bf--;
            }

            if (parent->_bf == 1 || parent->_bf == -1) {
                // 更新前为 0，子树总高度未变，停止回溯
                break;
            } else if (parent->_bf == 0) {
                // 较高侧变矮，子树总高度减 1，继续向上回溯
                Node* sub = parent;
                parent = parent->_parent;
                if (parent) {
                    fromLeft = (sub == parent->_left);
                }
            } else if (parent->_bf == 2 || parent->_bf == -2) {
                Node* newRoot = nullptr;
                if (parent->_bf == 2) {
                    Node* subR = parent->_right;
                    if (subR->_bf == 0) {
                        RotateL(parent);
                        parent->_bf = 1;
                        subR->_bf = -1;
                        break; // 高度不变，停止回溯
                    } else if (subR->_bf == 1) {
                        RotateL(parent);
                        newRoot = subR;
                    } else {
                        Node* subRL = subR->_left;
                        RotateRL(parent);
                        newRoot = subRL;
                    }
                } else {
                    Node* subL = parent->_left;
                    if (subL->_bf == 0) {
                        RotateR(parent);
                        parent->_bf = -1;
                        subL->_bf = 1;
                        break; // 高度不变，停止回溯
                    } else if (subL->_bf == -1) {
                        RotateR(parent);
                        newRoot = subL;
                    } else {
                        Node* subLR = subL->_right;
                        RotateLR(parent);
                        newRoot = subLR;
                    }
                }

                // 较高孩子 _bf != 0 时高度减 1，继续从新子根向上回溯
                parent = newRoot->_parent;
                if (parent) {
                    fromLeft = (newRoot == parent->_left);
                }
            } else {
                assert(false);
            }
        }

        return true;
    }

    Node* Find(const K& key) {
        Node* cur = _root;
        while (cur) {
            if (cur->_kv.first < key) {
                cur = cur->_right;
            } else if (cur->_kv.first > key) {
                cur = cur->_left;
            } else {
                return cur;
            }
        }
        return nullptr;
    }

    const Node* Find(const K& key) const {
        const Node* cur = _root;
        while (cur) {
            if (cur->_kv.first < key) {
                cur = cur->_right;
            } else if (cur->_kv.first > key) {
                cur = cur->_left;
            } else {
                return cur;
            }
        }
        return nullptr;
    }

    void InOrder() const {
        _InOrder(_root);
        std::cout << '\n';
    }

    int Height() const {
        return _Height(_root);
    }

    std::size_t Size() const {
        return _Size(_root);
    }

    bool IsBalanceTree() const {
        if (_root && _root->_parent != nullptr) {
            return false;
        }
        int height = 0;
        const K* prevKey = nullptr;
        return _CheckBalance(_root, height, prevKey);
    }

private:
    void RotateR(Node* parent) {
        Node* subL = parent->_left;
        Node* subLR = subL->_right;

        // 1. 将 subLR 过继为 parent 的左孩子；h=0 时 subLR 为空，必须先判空再改 _parent
        parent->_left = subLR;
        if (subLR) {
            subLR->_parent = parent;
        }

        // 2. 提前保存原祖父指针，防止修改 parent->_parent = subL 后丢失上层链接
        Node* parentParent = parent->_parent;
        subL->_right = parent;
        parent->_parent = subL;

        // 3. 将新子根 subL 接回整棵树：若原为树根则更新 _root，否则挂回祖父对应侧
        if (parentParent == nullptr) {
            _root = subL;
            subL->_parent = nullptr;
        } else {
            if (parent == parentParent->_left) {
                parentParent->_left = subL;
            } else {
                parentParent->_right = subL;
            }
            subL->_parent = parentParent;
        }

        // 4. 更新平衡因子
        parent->_bf = 0;
        subL->_bf = 0;
    }

    void RotateL(Node* parent) {
        Node* subR = parent->_right;
        Node* subRL = subR->_left;

        // 1. 过继 subRL 为 parent 的右孩子，判空后同步 _parent
        parent->_right = subRL;
        if (subRL) {
            subRL->_parent = parent;
        }

        // 2. 提前保存原祖父指针，防止覆盖后无法接回上层
        Node* parentParent = parent->_parent;
        subR->_left = parent;
        parent->_parent = subR;

        // 3. 将新子根 subR 接回整棵树（更新 _root 或祖父左右孩子）
        if (parentParent == nullptr) {
            _root = subR;
            subR->_parent = nullptr;
        } else {
            if (parent == parentParent->_left) {
                parentParent->_left = subR;
            } else {
                parentParent->_right = subR;
            }
            subR->_parent = parentParent;
        }

        // 4. 更新平衡因子
        parent->_bf = 0;
        subR->_bf = 0;
    }

    void RotateLR(Node* parent) {
        Node* subL = parent->_left;
        Node* subLR = subL->_right;
        // 必须在单旋之前保存 subLR->_bf，防止被随后的 RotateL/RotateR 清零
        int bf = subLR->_bf;

        RotateL(parent->_left);
        RotateR(parent);

        if (bf == 0) {
            subL->_bf = 0;
            subLR->_bf = 0;
            parent->_bf = 0;
        } else if (bf == -1) {
            subL->_bf = 0;
            subLR->_bf = 0;
            parent->_bf = 1;
        } else if (bf == 1) {
            subL->_bf = -1;
            subLR->_bf = 0;
            parent->_bf = 0;
        } else {
            assert(false);
        }
    }

    void RotateRL(Node* parent) {
        Node* subR = parent->_right;
        Node* subRL = subR->_left;
        // 必须在单旋之前保存 subRL->_bf，避免被随后的单旋覆盖
        int bf = subRL->_bf;

        RotateR(parent->_right);
        RotateL(parent);

        if (bf == 0) {
            subR->_bf = 0;
            subRL->_bf = 0;
            parent->_bf = 0;
        } else if (bf == 1) {
            subR->_bf = 0;
            subRL->_bf = 0;
            parent->_bf = -1;
        } else if (bf == -1) {
            subR->_bf = 1;
            subRL->_bf = 0;
            parent->_bf = 0;
        } else {
            assert(false);
        }
    }

    static void _InOrder(const Node* root) {
        if (root == nullptr) {
            return;
        }
        _InOrder(root->_left);
        std::cout << root->_kv.first << ':' << root->_kv.second << ' ';
        _InOrder(root->_right);
    }

    static int _Height(const Node* root) {
        if (root == nullptr) {
            return 0;
        }
        int leftHeight = _Height(root->_left);
        int rightHeight = _Height(root->_right);
        return (leftHeight > rightHeight ? leftHeight : rightHeight) + 1;
    }

    static std::size_t _Size(const Node* root) {
        if (root == nullptr) {
            return 0;
        }
        return 1 + _Size(root->_left) + _Size(root->_right);
    }

    static bool _CheckBalance(const Node* root, int& height, const K*& prevKey) {
        if (root == nullptr) {
            height = 0;
            return true;
        }

        if (root->_left && root->_left->_parent != root) {
            return false;
        }
        int leftHeight = 0;
        if (!_CheckBalance(root->_left, leftHeight, prevKey)) {
            return false;
        }

        if (prevKey != nullptr && !(*prevKey < root->_kv.first)) {
            return false;
        }
        prevKey = &root->_kv.first;

        if (root->_right && root->_right->_parent != root) {
            return false;
        }
        int rightHeight = 0;
        if (!_CheckBalance(root->_right, rightHeight, prevKey)) {
            return false;
        }

        int diff = rightHeight - leftHeight;
        if (std::abs(diff) >= 2 || root->_bf != diff) {
            return false;
        }

        height = std::max(leftHeight, rightHeight) + 1;
        return true;
    }

    static Node* _Copy(const Node* root, Node* parent) {
        if (root == nullptr) {
            return nullptr;
        }
        Node* newNode = new Node(root->_kv);
        newNode->_bf = root->_bf;
        newNode->_parent = parent;
        try {
            newNode->_left = _Copy(root->_left, newNode);
            newNode->_right = _Copy(root->_right, newNode);
        } catch (...) {
            _Destroy(newNode);
            throw;
        }
        return newNode;
    }

    static void _Destroy(Node* root) {
        if (root == nullptr) {
            return;
        }
        _Destroy(root->_left);
        _Destroy(root->_right);
        delete root;
    }

private:
    Node* _root = nullptr;
};

#endif // AVL_TREE_AVLTREE_H
