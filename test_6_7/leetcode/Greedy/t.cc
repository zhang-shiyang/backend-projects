#include <iostream>
#include <vector>
#include<algorithm>
using namespace std;

// 买卖股票的最佳时机
// 输入：[7,1,5,3,6,4]
// 输出：5
int maxProfit(vector<int> &prices)
{
    if (prices.empty())
        return 0;
    int minPrice = prices[0];
    int maxProfit = 0;
    for (int i = 1; i < prices.size(); ++i)
    {
        minPrice = min(minPrice, prices[i]);
        maxProfit = max(maxProfit, prices[i] - minPrice);
    }
    return maxProfit;
}
