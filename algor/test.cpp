#include <iostream>
#include <vector>
#include <unordered_map>
#include <algorithm>
using namespace std;

// 哈希
// 1. 两数之和
vector<int> towSum(vector<int> &nums, int target)
{
    unordered_map<int, int> mp; // 数值:下标
    for (int i = 0; i < nums.size(); i++)
    {
        int temp = target - nums[i]; // 计算当前数补数
        if (mp.find(temp) != mp.end())
        {
            return {mp[temp], i};
        }
        mp[nums[i]] = i;
    }
    return {};
}

// 2. 字母异味词分组
vector<vector<string>> groupAnagrams(vector<string> &strs)
{
    unordered_map<string, vector<string>> mp; // 排序后字符串:异味词列表
    for (string s : strs)
    {
        string key = s; // 排序后字符串
        sort(key.begin(), key.end());
        mp[key].push_back(s);
    }

    vector<vector<string>> res;
    for (auto &e : mp)
    {
        res.push_back(e.second);
    }
    return res;
}

// 3. 最长连续序列
int longestConsecutive(vector<int> &nums)
{
    if (nums.size())
        return 0;

    sort(nums.begin(), nums.end());
    int max_len = 1;
    int cur_len = 1;
    for (int i = 1; i < nums.size(); i++)
    {
        if (nums[i] == nums[i - 1])
            continue;
        else if (nums[i] == nums[i - 1] + 1)
            cur_len++;
        else
            cur_len = 1;

        max_len = max(max_len, cur_len);
    }
    return max_len;
}

// 双指针
// 1. 移动零
void moveZeroes(vector<int> &nums)
{
    int slow = 0;
    for (int fast = 0; fast < nums.size(); fast++)
    {
        if (nums[fast] != 0)
        {
            nums[slow] = nums[fast];
            ++slow;
        }
    }

    for (int i = slow; i < nums.size(); i++)
    {
        nums[i] = 0;
    }
}

// 2. 盛最多水的容器
int maxArea(vector<int> &height)
{
    int left = 0;
    int right = height.size() - 1;
    int max_area = 0;

    while (left < right)
    {
        int curr_area = (right - left) * min(height[left], height[right]);
        max_area = max(max_area, curr_area);

        if (height[left] < height[right])
            left++;
        else
            right--;
    }
    return max_area;
}

// 3. 三数之和(和为0)
vector<vector<int>> threeSum(vector<int> &nums)
{
    vector<vector<int>> res;
    sort(nums.begin(), nums.end());
    int n = nums.size();

    for (int i = 0; i < n; i++)
    {
        if (i > 0 && nums[i] == nums[i - 1]) // 去重
            continue;
        if (nums[i] > 0) // 减枝
            break;

        int left = i + 1;
        int right = n - 1;
        while (left < right)
        {
            int sum = nums[i] + nums[left] + nums[right];
            if (sum == 0)
            {
                res.push_back({nums[i], nums[left], nums[right]});

                while (left < right && nums[left] == nums[left + 1]) // 去重
                    left++;
                while (left < right && nums[right] == nums[right - 1])
                    right--;

                left++;
                right--;
            }
            else if (sum < 0)
            {
                left++;
            }
            else
            {
                right--;
            }
        }
    }
    return res;
}

// 普通数组
// 1. 最大子数组和
int maxSubArray(vector<int> &nums)
{
    int cur_sum = nums[0];
    int max_sum = nums[0];

    for (int i = 1; i < nums.size(); i++)
    {
        cur_sum = max(cur_sum + nums[i], nums[i]);
        max_sum = max(cur_sum, max_sum);
    }
    return max_sum;
}

// 2. 合并重叠区间
vector<vector<int>> merge(vector<vector<int>> &intervals)
{
    if (intervals.empty())
        return {};

    sort(intervals.begin(), intervals.end());
    vector<vector<int>> res;
    res.push_back(intervals[0]);

    for (int i = 1; i < intervals.size(); i++)
    {
        auto &last = res.back(); 
        int cur_start = intervals[i][0];
        int cur_end = intervals[i][1];

        if(cur_start<=last[1])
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