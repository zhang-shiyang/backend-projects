#pragma once
#include <iostream>
#include <cstring>
#include "SeqList.hpp"

#define NAME_MAX 10
#define SEX_MAX 5
#define TEL_MAX 20
#define ADDR_MAX 30

// 联系人结构体
struct PersonInfo
{
    char name[NAME_MAX];
    char sex[SEX_MAX];
    int age;
    char tel[TEL_MAX];
    char addr[ADDR_MAX];
};

// 通讯录 = 封装顺序表
class Contact
{
public:
    Contact() {}
    ~Contact() {}

    // 添加联系人
    void Add()
    {
        PersonInfo info;
        std::cout << "请输入姓名：";
        std::cin >> info.name;
        std::cout << "请输入性别：";
        std::cin >> info.sex;
        std::cout << "请输入年龄：";
        std::cin >> info.age;
        std::cout << "请输入电话：";
        std::cin >> info.tel;
        std::cout << "请输入地址：";
        std::cin >> info.addr;

        _sl.PushBack(info);
        std::cout << "添加成功！\n";
    }

    // 展示所有联系人
    void Show()
    {
        printf("%-10s %-5s %-5s %-15s %-20s\n",
               "姓名", "性别", "年龄", "电话", "地址");

        for (int i = 0; i < _sl.Size(); ++i)
        {
            auto &info = _sl[i];
            printf("%-10s %-5s %-5d %-15s %-20s\n",
                   info.name, info.sex, info.age, info.tel, info.addr);
        }
    }

    // 按姓名查找
    int Find(const char *name)
    {
        for (int i = 0; i < _sl.Size(); ++i)
        {
            if (strcmp(_sl[i].name, name) == 0)
                return i;
        }
        return -1;
    }

    // 删除联系人
    void Del()
    {
        char name[NAME_MAX];
        std::cout << "请输入要删除的姓名：";
        std::cin >> name;

        int pos = Find(name);
        if (pos == -1)
        {
            std::cout << "联系人不存在\n";
            return;
        }

        _sl.Erase(pos);
        std::cout << "删除成功！\n";
    }

    // 修改联系人
    void Modify()
    {
        char name[NAME_MAX];
        std::cout << "请输入要修改的姓名：";
        std::cin >> name;

        int pos = Find(name);
        if (pos == -1)
        {
            std::cout << "联系人不存在\n";
            return;
        }

        PersonInfo &info = _sl[pos];
        std::cout << "请输入新姓名：";
        std::cin >> info.name;
        std::cout << "请输入新性别：";
        std::cin >> info.sex;
        std::cout << "请输入新年龄：";
        std::cin >> info.age;
        std::cout << "请输入新电话：";
        std::cin >> info.tel;
        std::cout << "请输入新地址：";
        std::cin >> info.addr;

        std::cout << "修改成功！\n";
    }

    // 查找并打印
    void FindOne()
    {
        char name[NAME_MAX];
        std::cout << "请输入要查找的姓名：";
        std::cin >> name;

        int pos = Find(name);
        if (pos == -1)
        {
            std::cout << "联系人不存在\n";
            return;
        }

        auto &info = _sl[pos];
        printf("%-10s %-5s %-5s %-15s %-20s\n", "姓名", "性别", "年龄", "电话", "地址");
        printf("%-10s %-5s %-5d %-15s %-20s\n",
               info.name, info.sex, info.age, info.tel, info.addr);
    }

private:
    SeqList<PersonInfo> _sl; // C++11 模板顺序表
};