#include <iostream>
#include <vector>
#include <algorithm>
#include <unordered_map>
using namespace std;

// 无重复字符的最长子串
// 输入: s = "abcabcbb"
// 输出: 3
// 解释: 因为无重复字符的最长子串是 "abc"，所以其长度为 3。注意 "bca" 和 "cab" 也是正确答案。
int lengthOfLongestSubstring(string s)
{
    unordered_map<char, int> mp; // 字符:最后出现位置
    int left = 0;
    int max_len = 0;
    for (int right = 0; right < s.size(); right++)
    {
        char c = s[right];
        // 如果当前字符已经在窗口中出现过, 移动left到重复字符的下一个位置
        if (mp.count(c) && mp[c] >= left)
        {
            left = mp[c] + 1;
        }
        mp[c] = right; // 更新当前字符的最后出现位置
        max_len = max(max_len, right - left + 1);
    }
    return max_len;
}

// 找到字符串中所有字母异位词
// 输入: s = "cbaebabacd", p = "abc"
// 输出: [0,6]
// 解释:
// 起始索引等于 0 的子串是 "cba", 它是 "abc" 的异位词
// 起始索引等于 6 的子串是 "bac", 它是 "abc" 的异位词
vector<int> findAnagrams(string s, string p)
{
    vector<int> res;
    int n = s.size(), m = p.size();
    if (n < m)
        return res;
    vector<int> p_count(26, 0);
    vector<int> s_count(26, 0);

    // 统计p每个字符数量
    for (char c : p)
        p_count[c - 'a']++;

    // 统计s前m个字符数量
    for (int i = 0; i < m; i++)
        s_count[s[i] - 'a']++;

    if (s_count == p_count)
        res.push_back(0);

    for (int i = m; i < n; i++)
    {
        // s窗口右移
        s_count[s[i] - 'a']++;
        s_count[s[i - m] - 'a']--;
        if (s_count == p_count)
        {
            res.push_back(i - m + 1);
        }
    }
    return res;
}
