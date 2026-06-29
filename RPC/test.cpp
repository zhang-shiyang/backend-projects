#include <iostream>
#include <vector>
#include <map>
using namespace std;

long long sumCal(long long k)
{
    return (k + 1) * k / 2;
}

struct hole
{
    double dia; // 孔直径
    int id;     // 孔id
};

void MergeSameHold(vector<hole> &holeArr, map<double, vector<int>> &holeSameArr)
{
    holeSameArr.clear();
    for (auto &it : holeArr)
    {
        holeSameArr[it.dia].push_back(it.id);
    }
}

int main()
{
    int k;
    cout << "输入k: ";
    cin >> k;
    long long res = sumCal(k);
    cout << "结果为: " << res << endl << endl;

    vector<hole> holes =
        {
            {10.0, 1},
            {20.0, 2},
            {10.0, 3},
            {20.0, 4},
            {30.0, 5}};

    map<double, vector<int>> map;
    MergeSameHold(holes, map);
    for (auto &it : map)
    {
        cout << "孔直径 " << it.first << " 的孔ID: ";
        for (int x : it.second)
        {
            cout << x << " ";
        }
        cout << endl;
    }

    return 0;
}
