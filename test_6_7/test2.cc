// 1.成绩排序

#include <iostream>
#include <vector>
#include <algorithm>
using namespace std;

// 定义学生结构体
struct Student
{
    string name;
    int score;
    int id;
};

int main()
{
    int n, op;
    cin >> n >> op;

    vector<Student> v(n);
    for (int i = 0; i < n; i++)
    {
        cin >> v[i].name >> v[i].score;
        v[i].id = i; // 记录输入顺序
    }

    // 排序
    if (op == 0)
    {
        // 0: 降序,分数高在前,分数相同,先输入的在前
        sort(v.begin(), v.end(), [](const Student &a, const Student &b)
             {
            if(a.score!=b.score) return a.score>b.score;
            return a.id<b.id; });
    }
    else
    {
        // 1: 升序,分数低在前,分数相同,先输入的在前
        sort(v.begin(), v.end(), [](const Student &a, const Student &b)
             {
            if(a.score!=b.score) return a.score<b.score;
            return a.id<b.id; });
    }

    // 输出
    for (auto &s : v)
    {
        cout << s.name << " " << s.score << endl;
    }

    return 0;
}

// 64 位输出请用 printf("%lld")