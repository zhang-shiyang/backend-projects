#pragma once
#include <iostream>
#include <cassert>

// 单链表模板类
template <class T>
class SList
{
public:
    // 节点结构体
    struct Node
    {
        T _data;
        Node *_next;

        Node(const T &x)
            : _data(x),
              _next(nullptr)
        {
        }
    };

public:
    SList() = default;
    ~SList() { Destroy(); }

    // 打印
    void Print() const
    {
        Node *cur = _head;
        while (cur)
        {
            std::cout << cur->_data << "->";
            cur = cur->_next;
        }
        std::cout << "NULL\n";
    }

    // 尾插
    void PushBack(const T &x)
    {
        Node *newnode = new Node(x);
        // 如果头节点为空
        if (!_head)
        {
            _head = newnode;
            return;
        }

        // 找到尾节点并插入
        Node *tail = _head;
        while (tail->_next)
        {
            tail = tail->_next;
        }
        tail->_next = newnode;
    }

    // 头插
    void PushFront(const T &x)
    {
        Node *newnode = new Node(x);
        newnode->_next = _head;
        _head = newnode;
    }

    // 尾删
    void PopBack()
    {
        assert(_head);
        // 如果只有头结点
        if (!_head->_next)
        {
            delete _head;
            _head = nullptr;
            return;
        }

        // 找到尾节点和尾节点前一个节点
        Node *prev = nullptr;
        Node *tail = _head;
        while (tail->_next)
        {
            prev = tail;
            tail = tail->_next;
        }
        delete tail;
        prev->_next = nullptr;
    }

    // 头删
    void PopFront()
    {
        assert(_head);
        Node *next = _head->_next;
        delete _head;
        _head = next;
    }

    // 查找
    Node *Find(const T &x) const
    {
        Node *cur = _head;
        while (cur)
        {
            if (cur->_data == x)
                return cur;

            cur = cur->_next;
        }
        return nullptr;
    }

    // 在pos前插入
    void Insert(Node *pos, const T &x)
    {
        assert(pos);
        if (pos == _head)
        {
            PushFront(x);
            return;
        }

        // 找到pos前一个节点并插入
        Node *prev = _head;
        while (prev->_next != pos)
        {
            prev = prev->_next;
        }
        Node *newnode = new Node(x);
        newnode->_next = pos; // 先后再前
        prev->_next = newnode;
    }

    // 在pos后插入
    void InsertAfter(Node *pos, const T &x)
    {
        assert(pos);
        Node *newnode = new Node(x);
        newnode->_next = pos->_next; // 先后再前
        pos->_next = newnode;
    }

    // 删除pos位置
    void Erase(Node *pos)
    {
        assert(pos && _head);
        if (pos == _head)
        {
            PopFront();
            return;
        }

        // 找到pos前一个节点
        Node *prev = _head;
        while (prev->_next != pos)
        {
            prev = prev->_next;
        }
        prev->_next = pos->_next;
        delete pos;
    }

    // 删除pos后一个
    void EraseAfter(Node *pos)
    {
        assert(pos && pos->_next);
        Node *del = pos->_next;
        pos->_next = del->_next;
        delete del;
    }

    // 销毁链表
    void Destroy()
    {
        Node *cur = _head;
        while (cur)
        {
            Node *next = cur->_next;
            delete cur;
            cur = next;
        }
        _head = nullptr;
    }

private:
    Node *_head = nullptr; // 头节点
};
