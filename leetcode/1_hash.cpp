#include <iostream>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <algorithm>
using namespace std;

// 两数之和
// 输入：nums = [2,7,11,15], target = 9
// 输出：[0,1]
// 解释：因为 nums[0] + nums[1] == 9 ，返回 [0, 1]
vector<int> twoSum(vector<int> &nums, int target)
{
    unordered_map<int, int> map; // 数值:下标
    for (int i = 0; i < nums.size(); ++i)
    {
        int complement = target - nums[i];
        if (map.find(complement) != map.end())
        {
            return {map[complement], i};
        }
        map[nums[i]] = i;
    }
    return {};
}

// 字母异位词分组
// 输入: strs = ["eat", "tea", "tan", "ate", "nat", "bat"]
// 输出: [["bat"],["nat","tan"],["ate","eat","tea"]]

vector<vector<string>> groupAnagrams(vector<string> &strs)
{
    unordered_map<string, vector<string>> mp; // 排序字符串:异位词
    for (string s : strs)
    {
        string temp = s;
        sort(temp.begin(), temp.end());
        mp[temp].push_back(s);
    }

    vector<vector<string>> res;
    for (auto &e : mp)
    {
        res.push_back(e.second);
    }
    return res;
}

// 最长连续序列
// 输入：nums = [100,4,200,1,3,2]
// 输出：4
// 解释：最长数字连续序列是 [1, 2, 3, 4]。它的长度为 4
int longestConsecutive(vector<int> &nums)
{
    unordered_set<int> st(nums.begin(), nums.end());
    int maxLen = 0;
    for (int x : st)
    {
        // x是连续序列起点（没有比它小1的数）
        if (!st.count(x - 1))
        {
            int cur = x;
            int curLen = 1;
            while (st.count(cur + 1))
            {
                cur++;
                curLen++;
            }
            maxLen = max(maxLen, curLen);
        }
    }
    return maxLen;
}
