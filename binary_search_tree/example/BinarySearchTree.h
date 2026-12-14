//
// Created by HY on 2026/12/14.
//

#ifndef BINARY_SEARCH_TREE_BINARYSEARCHTREE_H
#define BINARY_SEARCH_TREE_BINARYSEARCHTREE_H

#include <iostream>

template<class K>
struct BSTNode
{
    K _key;
    BSTNode<K>* _left;
    BSTNode<K>* _right;

    BSTNode(const K& key)
        : _key(key), _left(nullptr), _right(nullptr)
    {
    }
};

template<class K>
class BST
{
    using Node = BSTNode<K>;

public:
    BST() = default;

    // 禁止浅拷贝，避免两棵树重复释放同一批节点。
    BST(const BST&) = delete;
    BST& operator=(const BST&) = delete;

    ~BST()
    {
        Destroy(_root);
    }

    bool Insert(const K& key)
    {
        return Insert(_root, key);
    }

    bool Find(const K& key) const
    {
        const Node* cur = _root;
        while (cur != nullptr)
        {
            if (key < cur->_key)
                cur = cur->_left;
            else if (cur->_key < key)
                cur = cur->_right;
            else
                return true;
        }
        return false;
    }

    bool Erase(const K& key)
    {
        // 查找目标节点，同时记录它的父节点。
        Node* parent = nullptr;
        Node* cur = _root;
        while (cur != nullptr)
        {
            if (key < cur->_key)
            {
                parent = cur;
                cur = cur->_left;
            }
            else if (cur->_key < key)
            {
                parent = cur;
                cur = cur->_right;
            }
            else
            {
                break;
            }
        }

        if (cur == nullptr)
            return false;

        // 有两个孩子时，复制右子树的最小值，然后改为删除后继节点。
        if (cur->_left != nullptr && cur->_right != nullptr)
        {
            Node* target = cur;
            parent = cur;
            cur = cur->_right;
            while (cur->_left != nullptr)
            {
                parent = cur;
                cur = cur->_left;
            }
            target->_key = cur->_key;
        }

        // 此时 cur 最多只有一个孩子。若是叶子，child 就是 nullptr。
        Node* child = cur->_left != nullptr ? cur->_left : cur->_right;
        if (parent == nullptr)
            _root = child;
        else if (parent->_left == cur)
            parent->_left = child;
        else
            parent->_right = child;

        delete cur;
        return true;
    }

    void InOrder() const
    {
        InOrder(_root);
    }

private:
    // root 是指针的引用，修改它就能更新根节点或父节点的孩子。
    bool Insert(Node*& root, const K& key)
    {
        if (root == nullptr)
        {
            root = new Node(key);
            return true;
        }

        Node* parent = nullptr;
        Node* cur = root;
        while (cur)
        {
            if (cur -> _key < key)
            {
                parent = cur;
                cur = cur ->_right;
            }else if (cur -> _key > key)
            {
                parent = cur;
                cur = cur -> _left;
            } else
            {
                return false;
            }

        }
        cur = new Node(key);
        if (parent -> _key < key)
        {
            parent -> _right = cur;
        }else
        {
            parent -> _left = cur;
        }
        return true;
    }

    // 中序遍历：左子树、根、右子树。
    void InOrder(const Node* root) const
    {
        if (root == nullptr)
            return;

        InOrder(root->_left);
        std::cout << root->_key << ' ';
        InOrder(root->_right);
    }

    // 先释放左右子树，再释放当前节点。
    void Destroy(Node* root)
    {
        if (root == nullptr)
            return;

        Destroy(root->_left);
        Destroy(root->_right);
        delete root;
    }

    Node* _root = nullptr;
};

#endif //BINARY_SEARCH_TREE_BINARYSEARCHTREE_H
