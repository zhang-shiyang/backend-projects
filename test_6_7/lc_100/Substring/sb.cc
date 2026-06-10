#include <iostream>
#include <vector>
#include <algorithm>
#include <unordered_map>
using namespace std;

// 和为 K 的子数组
// 输入：nums = [1,1,1], k = 2
// 输出：2

int subarraySum(vector<int> &nums, int k)
{
    unordered_map<int, int> mp; // 前缀和:次数
    mp[0] = 1;                  // 初始前缀和0出现1次
    int preSum = 0;
    int count = 0;
    for (int num : nums)
    {
        preSum += num;
        // 找有多少个 preSum - k 之前出现过
        if (mp.find(preSum - k) != mp.end())
        {
            count += mp[preSum - k];
        }
        mp[preSum]++;
    }
    return count;
}
