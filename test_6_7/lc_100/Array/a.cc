#include <iostream>
#include <vector>
#include <algorithm>
using namespace std;

// 最大子数组和
// 输入：nums = [-2,1,-3,4,-1,2,1,-5,4]
// 输出：6
// 解释：连续子数组 [4,-1,2,1] 的和最大，为 6
int maxSubArray(vector<int> &nums)
{
    int cur_sum = nums[0];
    int max_sum = nums[0];
    for (int i = 1; i < nums.size(); i++)
    {
        cur_sum = max(cur_sum + nums[i], nums[i]);
        max_sum = max(max_sum, cur_sum);
    }
    return max_sum;
}

// 合并区间
// 输入：intervals = [[1,3],[2,6],[8,10],[15,18]]
// 输出：[[1,6],[8,10],[15,18]]
// 解释：区间 [1,3] 和 [2,6] 重叠, 将它们合并为 [1,6]
vector<vector<int>> merge(vector<vector<int>> &intervals)
{
    if (intervals.empty())
        return {};

    sort(intervals.begin(), intervals.end());
    vector<vector<int>> res;
    res.push_back(intervals[0]);
    for (int i = 1; i < intervals.size(); i++)
    {
        auto &last = res.back(); // 结果数组的最后一个区间
        int cur_start = intervals[i][0];
        int cur_end = intervals[i][1];
        if (cur_start <= last[1])
        {
            last[1] = max(last[1], cur_end);
        }
        else
        {
            res.push_back(intervals[i]);
        }
    }
    return res;
}

// 轮转数组
// 输入: nums = [1,2,3,4,5,6,7], k = 3
// 输出: [5,6,7,1,2,3,4]
// 解释:
// 向右轮转 1 步: [7,1,2,3,4,5,6]
// 向右轮转 2 步: [6,7,1,2,3,4,5]
// 向右轮转 3 步: [5,6,7,1,2,3,4]

void rotate(vector<int> &nums, int k)
{
    int n = nums.size();
    if (n == 0 || k == 0)
        return;

    k %= n;
    reverse(nums.begin(), nums.end());
    reverse(nums.begin(), nums.begin() + k);
    reverse(nums.begin() + k, nums.end());
}

// 除了自身以外数组的乘积
// 输入: nums = [1,2,3,4]
// 输出: [24,12,8,6]
vector<int> productExceptSelf(vector<int> &nums)
{
    int n = nums.size();
    vector<int> res(n, 1);
    // 填充左侧乘积
    for (int i = 1; i < n; ++i)
    {
        res[i] = res[i - 1] * nums[i - 1];
    }
    // 从右遍历，维护右侧乘积，相乘得到结果
    int suffix = 1;
    for (int i = n - 1; i >= 0; --i)
    {
        res[i] = res[i] * suffix;
        suffix = suffix * nums[i];
    }
    return res;
}
