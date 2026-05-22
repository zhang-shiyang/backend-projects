#pragma once
#include <iostream>
#include <memory>
#include <cassert>
#include <queue>

template <class T>
struct BinaryTreeNode
{
    T _data;
    std::unique_ptr<BinaryTreeNode<T>> _left;
    std::unique_ptr<BinaryTreeNode<T>> _right;

    BinaryTreeNode(const T &val)
        : _data(val),
          _left(nullptr),
          _right(nullptr)
    {
    }
};

template <class T>
class BinaryTree
{
    using Node = BinaryTreeNode<T>;

public:
    std::unique_ptr<Node> root;

    // 手动创建二叉树
    void CreateBinaryTree()
    {
        root = std::make_unique<Node>(1);
        root->_left = std::make_unique<Node>(2);
        root->_right = std::make_unique<Node>(4);
        root->_left->_left = std::make_unique<Node>(3);
        root->_right->_left = std::make_unique<Node>(5);
        root->_right->_right = std::make_unique<Node>(6);
    }

    // 前序遍历
    void PrevOrder(Node *node) const
    {
        // 空节点
        if (!node)
        {
            std::cout << "N ";
            return;
        }
        std::cout << node->_data << " ";
        PrevOrder(node->_left.get());
        PrevOrder(node->_right.get());
    }

    // 中序遍历
    void InOrder(Node *node) const
    {
        if (!node)
        {
            std::cout << "N ";
            return;
        }
        InOrder(node->_left.get());
        std::cout << node->_data << " ";
        InOrder(node->_right.get());
    }

    // 后序遍历
    void PostOrder(Node *node) const
    {
        if (!node)
        {
            std::cout << "N ";
            return;
        }
        PostOrder(node->_left.get());
        PostOrder(node->_right.get());
        std::cout << node->_data << " ";
    }

    // 层序遍历
    void LevelOrder(Node* node) const 
    {
        if(!node)
            return;

        std::queue<Node *> q;
        q.push(node);
        
        while(!q.empty())
        {
            Node *front = q.front();
            q.pop();

            std::cout << front->_data << " ";

            // 左孩子入队
            if(front->_left)
                q.push(front->_left.get());
            
            // 右孩子入队
            if(front->_right)
                q.push(front->_right.get());
        }
    }

    // 节点总数
    int TreeSize(Node *node) const
    {
        // 为空返回0
        return !node ? 0 : TreeSize(node->_left.get()) + TreeSize(node->_right.get()) + 1;
    }

    // 叶子节点数
    int TreeLeafSize(Node *node) const
    {
        if (!node)
            return 0;
        if (!node->_left && !node->_right)
            return 1;
        return TreeLeafSize(node->_left.get()) + TreeLeafSize(node->_right.get());
    }

    // 树的高度
    int TreeHeight(Node *node) const
    {
        if (!node)
            return 0;
        int lh = TreeHeight(node->_left.get());
        int rh = TreeHeight(node->_right.get());
        return std::max(lh, rh) + 1;
    }

    // 第k层节点数
    int TreeLevelKSize(Node *node, int k) const
    {
        if (!node)
            return 0;
        if (k == 1)
            return 1;
        return TreeLevelKSize(node->_left.get(), k - 1) + TreeLevelKSize(node->_right.get(), k - 1);
    }

    // 查找值为x的节点
    Node *TreeFind(Node *node, const T &x) const
    {
        if (!node)
            return nullptr;
        if (node->_data == x)
            return node;

        Node *left = TreeFind(node->_left.get(), x);
        if (left)
            return left;

        return TreeFind(node->_right.get(), x);
    }

    // 判断完全二叉树(队列实现)
    bool TreeComplete(Node *node) const
    {
        if (!node)
            return true;

        std::queue<Node *> q;
        q.push(node);

        while (!q.empty())
        {
            Node *front = q.front();
            q.pop();

            if (!front)
                break;

            q.push(front->_left.get());
            q.push(front->_right.get());
        }

        while (!q.empty())
        {
            Node *front = q.front();
            q.pop();
            if (front)
                return false;
        }
        return true;
    }
};