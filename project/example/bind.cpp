#include<iostream>
#include<string>
#include<functional>
#include<vector>

void print(const std::string& str,int num)
{
    std::cout << str << num << std::endl;
}

int main()
{
    using Task = std::function<void()>;
    std::vector<Task> array;
    array.push_back(std::bind(print, "hello", 10));
    array.push_back(std::bind(print, "leihou", 20));
    array.push_back(std::bind(print, "nihao", 30));
    array.push_back(std::bind(print, "world", 40));

    for(auto& f:array)
    {
        f();
    }
    return 0;
}