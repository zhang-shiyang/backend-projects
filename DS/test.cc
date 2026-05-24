// #include<iostream>
// #include"SeqList.hpp"

// int main()
// {
//     SeqList<int> sl;

//     sl.PushBack(1);
//     sl.PushBack(2);
//     sl.PushBack(3);
//     sl.PushBack(4);
//     sl.Print();       // 1 2 3 4

//     sl.PushFront(0);
//     sl.Print();       // 0 1 2 3 4

//     sl.PopBack();
//     sl.Print();       // 0 1 2 3

//     sl.PopFront();
//     sl.Print();       // 1 2 3

//     sl.Insert(1, 99);
//     sl.Print();       // 1 99 2 3

//     sl.Erase(2);
//     sl.Print();       // 1 99 3

//     // double 类型也能直接用
//     SeqList<double> dsl;
//     dsl.PushBack(1.1);
//     dsl.PushBack(2.2);
//     dsl.Print();

//     return 0;
// }

// #include<iostream>
// #include"SList.hpp"

// int main()
// {
//     SList<int> sl;

//     // 尾插
//     sl.PushBack(1);
//     sl.PushBack(2);
//     sl.PushBack(3);
//     sl.PushBack(4);
//     sl.Print(); // 1->2->3->4->NULL

//     // 头插
//     sl.PushFront(0);
//     sl.Print(); // 0->1->2->3->4->NULL

//     // 尾删
//     sl.PopBack();
//     sl.Print(); // 0->1->2->3->NULL

//     // 头删
//     sl.PopFront();
//     sl.Print(); // 1->2->3->NULL

//     // 查找 + 前插
//     auto pos = sl.Find(2);
//     sl.Insert(pos, 99);
//     sl.Print(); // 1->99->2->3->NULL

//     // 删指定位置
//     sl.Erase(pos);
//     sl.Print(); // 1->99->3->NULL

//     return 0;
// }

// #include <iostream>
// #include <cassert>
// #include "List.hpp"

// int main()
// {
//     List<int> lt;

//     // 尾插
//     lt.PushBack(1);
//     lt.PushBack(2);
//     lt.PushBack(3);
//     lt.PushBack(4);
//     lt.Print(); // 1->2->3->4->NULL

//     // 头插
//     lt.PushFront(0);
//     lt.Print(); // 0->1->2->3->4->NULL

//     // 尾删
//     lt.PopBack();
//     lt.Print(); // 0->1->2->3->NULL

//     // 头删
//     lt.PopFront();
//     lt.Print(); // 1->2->3->NULL

//     // 查找 + 插入
//     auto pos = lt.Find(2);
//     lt.Insert(pos, 99);
//     lt.Print(); // 1->2->99->3->NULL

//     // 删除
//     lt.Erase(pos);
//     lt.Print(); // 1->99->3->NULL

//     return 0;
// }

// #include <iostream>
// #include "Stack.hpp"

// int main()
// {
//     Stack<int> s;

//     // 入栈
//     s.Push(1);
//     s.Push(2);
//     s.Push(3);
//     s.Push(4);

//     // 打印大小
//     std::cout << "size: " << s.Size() << std::endl;

//     // 遍历输出栈顶
//     while (!s.Empty())
//     {
//         std::cout << s.Top() << " ";
//         s.Pop();
//     }
//     std::cout << std::endl;

//     return 0;
// }

// #include <iostream>
// #include "Queue.hpp"

// int main()
// {
//     Queue<int> q;

//     // 入队
//     q.Push(1);
//     q.Push(2);
//     q.Push(3);
//     q.Push(4);

//     // 大小
//     std::cout << "size: " << q.Size() << std::endl;

//     // 队头、队尾
//     std::cout << "front: " << q.Front() << std::endl;
//     std::cout << "back: " << q.Back() << std::endl;

//     // 遍历输出
//     while (!q.Empty())
//     {
//         std::cout << q.Front() << " ";
//         q.Pop();
//     }
//     std::cout << std::endl;

//     return 0;
// }

// #include<iostream>
// #include"Heap.hpp"

// int main()
// {
//     Heap<int> hp;
//     int a[] = { 4,2,8,1,5,6,9,7,3,2 };
//     int len = sizeof(a) / sizeof(a[0]);

//     // 插入建堆
//     for (int i = 0; i < len; ++i)
//         hp.Push(a[i]);

//     // 依次取堆顶并删除
//     while (!hp.Empty())
//     {
//         std::cout << hp.Top() << " ";
//         hp.Pop();
//     }
//     std::cout << std::endl;

//     return 0;
// }

// #include <iostream>
// #include "Heap.hpp"

// int main()
// {
//     int arr[] = {4, 2, 8, 1, 5, 6, 9, 7, 3};
//     int len = sizeof(arr) / sizeof(arr[0]);

//     Heap<int>::HeapSort(arr, len);

//     for (int i = 0; i < len; ++i)
//     {
//         std::cout << arr[i] << " ";
//     }
//     std::cout << std::endl;
//     return 0;
// }

// #include <iostream>
// #include "Heap.hpp"

// void TestTopK()
// {
//     int n = 10000;
//     int* a = new int[n];
//     srand((unsigned int)time(0));

//     // 生成随机数
//     for (int i = 0; i < n; ++i)
//     {
//         a[i] = rand() % 1000000;
//     }

//     // 手动插入 10 个更大的数
//     a[5] = 1000000 + 1;
//     a[1231] = 1000000 + 2;
//     a[531] = 1000000 + 3;
//     a[5121] = 1000000 + 4;
//     a[115] = 1000000 + 5;
//     a[2335] = 1000000 + 6;
//     a[9999] = 1000000 + 7;
//     a[76] = 1000000 + 8;
//     a[423] = 1000000 + 9;
//     a[3144] = 1000000 + 10;

//     Heap<int> hp;
//     hp.TopK(a, n, 10);

//     delete[] a;
// }

// int main()
// {
//     TestTopK();
//     return 0;
// }

// #include <iostream>
// #include "BinaryTree.hpp"

// int main()
// {
//     BinaryTree<int> bt;
//     bt.CreateBinaryTree(); // 创建二叉树

//     std::cout << "层序遍历：";
//     bt.LevelOrder(bt.root.get());
//     std::cout << "\n";

//     std::cout << "前序遍历：";
//     bt.PrevOrder(bt.root.get());
//     std::cout << "\n";

//     std::cout << "中序遍历：";
//     bt.InOrder(bt.root.get());
//     std::cout << "\n";

//     std::cout << "后序遍历：";
//     bt.PostOrder(bt.root.get());
//     std::cout << "\n\n";

//     std::cout << "节点总数：" << bt.TreeSize(bt.root.get()) << "\n";
//     std::cout << "叶子节点数：" << bt.TreeLeafSize(bt.root.get()) << "\n";
//     std::cout << "树高度：" << bt.TreeHeight(bt.root.get()) << "\n";
//     std::cout << "第3层节点数：" << bt.TreeLevelKSize(bt.root.get(), 3) << "\n";

//     int x = 5;
//     auto find = bt.TreeFind(bt.root.get(), x);
//     if (find)
//         std::cout << "找到了 " << x << "\n";
//     else
//         std::cout << "没找到 " << x << "\n";

//     std::cout << "是否完全二叉树：" << bt.TreeComplete(bt.root.get()) << std::endl;

//     return 0;
// }

// #include<iostream>
// #include "string.hpp"

// int main()
// {
// 	zsy::string s1("hello");
// 	zsy::string s2 = s1;
// 	s1 += " world";
// 	cout << s1 << endl;
// 	return 0;
// }

// #include "vector.hpp"
// using namespace zsy;

// int main()
// {
//     vector<int> v;
//     v.push_back(1);
//     v.push_back(2);
//     v.push_back(3);
//     v.push_back(4);

//     print_vector(v);

//     vector<int> v2 = v;
//     print_vector(v2);

//     v2.insert(v2.begin() + 1, 99);
//     print_vector(v2);

//     v2.erase(v2.begin() + 2);
//     print_vector(v2);

//     return 0;
// }

// #include <iostream>
// #include "list.hpp"
// using namespace zsy;

// int main()
// {
// 	list<int> lt{1, 2, 3, 4, 5};
// 	print_container(lt);

// 	list<int> cp = lt;
// 	cp.push_back(6);
// 	print_container(cp);

// 	return 0;
// }

#include <iostream>

void Swap(int& a,int& b)
{
	int tmp = std::move(a);
	a = std::move(b);
	b = std::move(tmp);
}

// 一趟划分
int PartSort(int *a, int left, int right)
{
	int keyi = left;
	int begin = left;
	int end = right;

	while (begin < end)
	{
		// 左边找大于基准值的数
		while (begin < end && a[end] <= a[keyi])
			++begin;

		// 右边找小于基准值的数
		while (begin < end && a[end] >= a[keyi])
			--end;

		Swap(a[begin], a[end]);
	}

	// 更新基准值
	Swap(a[keyi], a[begin]);
	return begin;
}

void QuickSort(int* a,int left,int right)
{
	// 终止条件
	if(left>=right)
		return;

	// 一趟划分, 确定基准
	int keyi = PartSort(a, left, right);

	// 左右区间递归
	QuickSort(a, left, keyi - 1);
	QuickSort(a,keyi+1,right)
}