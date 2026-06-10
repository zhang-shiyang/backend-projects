#include <iostream>
#include <vector>
#include <algorithm>
using namespace std;

// 买卖股票的最佳时机
// 输入：[7,1,5,3,6,4]
// 输出：5
// 解释：在第 2 天（股票价格 = 1）的时候买入，在第 5 天（股票价格 = 6）的时候卖出，最大利润 = 6-1 = 5 。
// 注意利润不能是 7-1 = 6, 因为卖出价格需要大于买入价格；同时，你不能在买入前卖出股票。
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

// 跳跃游戏
// 输入：nums = [2,3,1,1,4]
// 输出：true
// 解释：可以先跳1步，从下标0到达下标1, 然后再从下标1跳3步到达最后一个下标
bool canJump(vector<int> &nums)
{
    int n = nums.size();
    int maxReach = 0; // 能到达的最远位置
    for (int i = 0; i < n; ++i)
    {
        if (i > maxReach)
            return false;
        maxReach = max(maxReach, i + nums[i]);
        if (maxReach >= n - 1) // 已经能到达终点,提前退出
            return true;
    }
    return maxReach >= n - 1;
}

