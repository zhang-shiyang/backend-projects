#include <iostream>
#include "Contact.hpp"

// 菜单
void menu()
{
    std::cout << "----------------------------------\n";
    std::cout << " 1. 添加    2. 删除    3. 修改 \n";
    std::cout << " 4. 查找    5. 展示    0. 退出 \n";
    std::cout << "----------------------------------\n";
}

int main()
{
    Contact con;
    int choice;

    do
    {
        menu();
        std::cout << "请选择：";
        std::cin >> choice;

        switch (choice)
        {
        case 1:
            con.Add();
            break;
        case 2:
            con.Del();
            break;
        case 3:
            con.Modify();
            break;
        case 4:
            con.FindOne();
            break;
        case 5:
            con.Show();
            break;
        case 0:
            std::cout << "退出成功\n";
            break;
        default:
            std::cout << "输入错误\n";
        }
    } while (choice != 0);

    return 0;
}