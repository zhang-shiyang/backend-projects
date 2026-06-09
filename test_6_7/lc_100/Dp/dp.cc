#include <iostream>
#include <vector>
#include <algorithm>
#include <climits>
using namespace std;

// 爬楼梯
// 输入：n = 3
// 输出：3
// 解释：有三种方法可以爬到楼顶
// 1. 1 阶 + 1 阶 + 1 阶
// 2. 1 阶 + 2 阶
// 3. 2 阶 + 1 阶
int climbStairs(int n)
{
    vector<int> dp(n + 1);
    if (n == 1)
        return 1;
    dp[1] = 1; // [1]表示目标是1
    dp[2] = 2;
    for (int i = 3; i <= n; i++)
    {
        dp[i] = dp[i - 2] + dp[i - 1];
    }
    return dp[n];
}

// 杨辉三角
// 输入: numRows = 5
// 输出: [[1],[1,1],[1,2,1],[1,3,3,1],[1,4,6,4,1]]
vector<vector<int>> generate(int numRows)
{
    vector<vector<int>> res;
    for (int i = 0; i < numRows; i++) // 行
    {
        vector<int> row;
        for (int j = 0; j <= i; j++) // 列
        {
            if (j == 0 || j == i)
                row.push_back(1);
            else
                row.push_back(res[i - 1][j - 1] + res[i - 1][j]);
        }
        res.push_back(row);
    }
    return res;
}

// 打家劫舍
// 输入：[1,2,3,1]
// 输出：4
// 解释：偷窃 1 号房屋 (金额 = 1) ，然后偷窃 3 号房屋 (金额 = 3)
//      偷窃到的最高金额 = 1 + 3 = 4
int rob(vector<int> &nums)
{
    int n = nums.size();
    if (n == 0)
        return 0;
    if (n == 1)
        return nums[0];
    vector<int> dp(n + 1, 0);
    dp[1] = nums[0];
    for (int i = 2; i <= n; i++)
    {
        dp[i] = max(dp[i - 1], dp[i - 2] + nums[i - 1]);
    }
    return dp[n];
}

// 完全平方数
// 输入：n = 12
// 输出：3
// 解释：12 = 4 + 4 + 4
int numSquares(int n)
{
    vector<int> dp(n + 1, INT_MAX / 2);
    dp[0] = 0;
    for (int i = 1; i <= n; ++i)
    {
        for (int k = 1; k * k <= i; ++k)
        {
            int square = k * k;
            dp[i] = min(dp[i], dp[i - square] + 1);
        }
    }
    return dp[n];
}

// 零钱兑换
// 输入：coins = [1, 2, 5], amount = 11
// 输出：3
// 解释：11 = 5 + 5 + 1
int coinChange(vector<int> &coins, int amount)
{
    vector<int> dp(amount + 1, INT_MAX / 2);
    dp[0] = 0;
    for (int i = 1; i <= amount; ++i)
    {
        for (int coin : coins)
        {
            if (coin <= i) // 硬币面值不能大于当前金额
            {
                dp[i] = min(dp[i], dp[i - coin] + 1);
            }
        }
    }
    return dp[amount] == INT_MAX / 2 ? -1 : dp[amount];
}
