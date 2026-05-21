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


#include<iostream>
#include"SList.hpp"

int main()
{
    SList<int> sl;

    // 尾插
    sl.PushBack(1);
    sl.PushBack(2);
    sl.PushBack(3);
    sl.PushBack(4);
    sl.Print(); // 1->2->3->4->NULL

    // 头插
    sl.PushFront(0);
    sl.Print(); // 0->1->2->3->4->NULL

    // 尾删
    sl.PopBack();
    sl.Print(); // 0->1->2->3->NULL

    // 头删
    sl.PopFront();
    sl.Print(); // 1->2->3->NULL

    // 查找 + 前插
    auto pos = sl.Find(2);
    sl.Insert(pos, 99);
    sl.Print(); // 1->99->2->3->NULL

    // 删指定位置
    sl.Erase(pos);
    sl.Print(); // 1->99->3->NULL

    return 0;
}