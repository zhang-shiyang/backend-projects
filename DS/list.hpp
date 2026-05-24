#pragma once
#include <iostream>
#include <assert.h>
#include <algorithm>
using namespace std;

namespace zsy
{
	// 双向链表节点结构
	template<class T>
	struct list_node
	{
		T _data;
		list_node<T>* _next;
		list_node<T>* _prev;

		// 节点构造
		list_node(const T& data = T())
			:_data(data)
			,_next(nullptr)
			,_prev(nullptr)
		{}
	};

	// 链表迭代器（封装节点指针）
	template<class T, class Ref, class Ptr>
	struct list_iterator
	{
		typedef list_node<T> Node;
		typedef list_iterator<T, Ref, Ptr> Self;

		Node* _node;

		// 用节点构造迭代器
		list_iterator(Node* node)
			:_node(node)
		{}

		// 解引用
		Ref operator*()
		{
			return _node->_data;
		}

		// 箭头访问（支持结构体 ->）
		Ptr operator->()
		{
			return &_node->_data;
		}

		// 前置++
		Self& operator++()
		{
			_node = _node->_next;
			return *this;
		}

		// 前置--
		Self& operator--()
		{
			_node = _node->_prev;
			return *this;
		}

		// 后置++
		Self operator++(int)
		{
			Self tmp = *this;
			_node = _node->_next;
			return tmp;
		}

		// 后置--
		Self operator--(int)
		{
			Self tmp = *this;
			_node = _node->_prev;
			return tmp;
		}

		bool operator!=(const Self& s) const
		{
			return _node != s._node;
		}

		bool operator==(const Self& s) const
		{
			return _node == s._node;
		}
	};

	// 双向带头循环链表
	template<class T>
	class list
	{
		typedef list_node<T> Node;
	public:
		typedef list_iterator<T, T&, T*> iterator;
		typedef list_iterator<T, const T&, const T*> const_iterator;

		// 迭代器
		iterator begin()
		{
			return _head->_next;
		}

		iterator end()
		{
			return _head;
		}

		const_iterator begin() const
		{
			return _head->_next;
		}

		const_iterator end() const
		{
			return _head;
		}

		// 空初始化：创建哨兵位
		void empty_init()
		{
			_head = new Node;
			_head->_next = _head;
			_head->_prev = _head;
			_size = 0;
		}

		// 默认构造
		list()
		{
			empty_init();
		}

		// 初始化列表构造
		list(initializer_list<T> il)
		{
			empty_init();
			for (auto& e : il)
				push_back(e);
		}

		// 拷贝构造
		list(const list<T>& lt)
		{
			empty_init();
			for (auto& e : lt)
				push_back(e);
		}

		// 交换
		void swap(list<T>& lt)
		{
			std::swap(_head, lt._head);
			std::swap(_size, lt._size);
		}

		// 赋值重载（现代写法）
		list<T>& operator=(list<T> lt)
		{
			swap(lt);
			return *this;
		}

		// 清空数据
		void clear()
		{
			auto it = begin();
			while (it != end())
				it = erase(it);
		}

		// 析构
		~list()
		{
			clear();
			delete _head;
			_head = nullptr;
		}

		// 尾插
		void push_back(const T& x)
		{
			insert(end(), x);
		}

		// 头插
		void push_front(const T& x)
		{
			insert(begin(), x);
		}

		// 指定位置插入
		iterator insert(iterator pos, const T& x)
		{
			Node* newnode = new Node(x);
			Node* cur = pos._node;
			Node* prev = cur->_prev;

			// 建立链接
			prev->_next = newnode;
			newnode->_prev = prev;
			newnode->_next = cur;
			cur->_prev = newnode;

			++_size;
			return newnode;
		}

		// 删除指定位置
		iterator erase(iterator pos)
		{
			assert(pos != end());

			Node* prev = pos._node->_prev;
			Node* next = pos._node->_next;

			// 去链接
			prev->_next = next;
			next->_prev = prev;
			delete pos._node;

			--_size;
			return next;
		}

		// 尾删
		void pop_back()
		{
			erase(--end());
		}

		// 头删
		void pop_front()
		{
			erase(begin());
		}

		size_t size() const
		{
			return _size;
		}

		bool empty() const
		{
			return _size == 0;
		}

	private:
		Node* _head;	 // 哨兵位头节点
		size_t _size;	 // 有效节点个数
	};

	// 测试结构体
	struct AA
	{
		int _a1 = 1;
		int _a2 = 2;
	};

	// 通用打印
	template<class Container>
	void print_container(const Container& con)
	{
		auto it = con.begin();
		while (it != con.end())
		{
			cout << *it << " ";
			++it;
		}
		cout << endl;
	}
}