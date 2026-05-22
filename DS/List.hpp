#pragma once
#include <iostream>
#include <cassert>

template <class T>
class List
{
public:
    // 双向链表节点
    struct Node
    {
        T _data;
        Node *_prev;
        Node *_next;

        Node(const T &x)
            : _data(x),
              _prev(nullptr),
              _next(nullptr)
        {
        }
    };

public:
    // 构造: 创建哨兵位
    List()
    {
        _head = new Node(-1);
        _head->_next = _head;
        _head->_prev = _head;
    }

    // 析构: 销毁整个链表
    ~List()
    {
        Clear();
        delete _head;
        _head = nullptr;
    }

    // 清空链表(保留哨兵位)
    void Clear()
    {
        Node *cur = _head->_next;
        while (cur != _head)
        {
            Node *next = cur->_next;
            delete cur;
            cur = next;
        }
        _head->_next = _head;
        _head->_prev = _head;
    }

    // 打印
    void Print() const
    {
        Node *cur = _head->_next;
        while (cur != _head)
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
        Node *tail = _head->_prev;

        newnode->_prev = tail;
        newnode->_next = _head;

        tail->_next = newnode;
        _head->_prev = newnode;
    }

    // 头插
    void PushFront(const T &x)
    {
        Node *newnode = new Node(x);
        // 除哨兵位第一个节点
        Node *first = _head->_next;

        newnode->_prev = _head;
        newnode->_next = first;

        first->_prev = newnode;
        _head->_next = newnode;
    }

    // 尾删
    void PopBack()
    {
        assert(_head->_next != _head);
        Node *del = _head->_prev;
        Node *prev = del->_prev;

        prev->_next = _head;
        _head->_prev = prev;
        delete del;
    }

    // 头删
    void PopFront()
    {
        assert(_head->_next != _head);
        Node *del = _head->_next;
        Node *next = del->_next;

        _head->_next = next;
        next->_prev = _head;
        delete del;
    }

    // 查找
    Node *Find(const T &x) const
    {
        Node *cur = _head->_next;
        while (cur != _head)
        {
            if (cur->_data == x)
                return cur;

            cur = cur->_next;
        }
        return nullptr;
    }

    // 在pos后插入
    void Insert(Node *pos, const T &x)
    {
        assert(pos);
        Node *newnode = new Node(x);
        Node *next = pos->_next;

        newnode->_prev = pos;
        newnode->_next = next;

        pos->_next = newnode;
        next->_prev = newnode;
    }

    // 删除pos位置
    void Erase(Node *pos)
    {
        assert(pos && pos != _head);
        Node *prev = pos->_prev;
        Node *next = pos->_next;

        prev->_next = next;
        next->_prev = prev;
        delete pos;
    }

private:
    Node *_head; // 哨兵位
};