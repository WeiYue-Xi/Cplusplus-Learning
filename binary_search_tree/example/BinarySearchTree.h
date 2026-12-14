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
class BinarySearchTree
{
    using Node = BSTNode<K>;

public:
    BinarySearchTree() = default;

    // 禁止浅拷贝，避免两棵树重复释放同一批节点。
    BinarySearchTree(const BinarySearchTree&) = delete;
    BinarySearchTree& operator=(const BinarySearchTree&) = delete;

    ~BinarySearchTree()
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
        return Erase(_root, key);
    }

    void InOrder(std::ostream& out = std::cout) const
    {
        InOrder(_root, out);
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

    bool Erase(Node*& root, const K& key)
    {
        if (root == nullptr)
            return false;

        if (key < root->_key)
            return Erase(root->_left, key);
        if (root->_key < key)
            return Erase(root->_right, key);

        // 有两个孩子：用右子树的最小值替换，再删除原来的最小节点。
        if (root->_left != nullptr && root->_right != nullptr)
        {
            Node* successor = root->_right;
            while (successor->_left != nullptr)
                successor = successor->_left;

            root->_key = successor->_key;
            return Erase(root->_right, root->_key);
        }

        // 只有一个孩子就让它接替当前节点，叶子节点则替换为空。
        Node* old = root;
        if (root->_left != nullptr)
            root = root->_left;
        else
            root = root->_right;

        delete old;
        return true;
    }

    // 中序遍历：左子树、根、右子树。
    void InOrder(const Node* root, std::ostream& out) const
    {
        if (root == nullptr)
            return;

        InOrder(root->_left, out);
        out << root->_key << ' ';
        InOrder(root->_right, out);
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
