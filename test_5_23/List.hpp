#include<iostream>
#include<cassert>

template <class T>
class List
{
public:
    struct Node
    {
        T &_data;
        Node *_prev;
        Node *_next;

        Node(const T &x)
            : _data(x),
              _prev(nullptr),
              _next(nullptr)
              {}
    };

public:
    // 构造: 创建哨兵位
    List()
    {
        _headnew
    }
    // 析构: 销毁链表

private:
    Node *_head;
};