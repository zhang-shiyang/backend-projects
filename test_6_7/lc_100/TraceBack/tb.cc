#include <iostream>
#include <vector>
#include <algorithm>
#include <climits>
using namespace std;

// 全排列
// 输入：nums = [1,2,3]
// 输出：[[1,2,3],[1,3,2],[2,1,3],[2,3,1],[3,1,2],[3,2,1]]

vector<vector<int>> permute(vector<int> &nums)
{
    vector<vector<int>> res;
    vector<int> path;
    vector<bool> used(nums.size(), false);
    dfs(nums, res, path, used);
    return res;
}

void dfs(vector<int> &nums, vector<vector<int>> &res, vector<int> &path, vector<bool> &used)
{
    if (path.size() == nums.size())
    {
        res.push_back(path);
        return;
    }
    for (int i = 0; i < nums.size(); i++)
    {
        if (!used[i])
        {
            used[i] = true;
            path.push_back(nums[i]);
            dfs(nums, res, path, used);
            path.pop_back(); // 回溯撤销
            used[i] = false;
        }
    }
}

// 子集
// 输入：nums = [1,2,3]
// 输出：[[],[1],[2],[1,2],[3],[1,3],[2,3],[1,2,3]]
vector<vector<int>> subsets(vector<int> &nums)
{
    vector<vector<int>> res;
    vector<int> path;
    dfs(nums, res, path, 0);
    return res;
}

void dfs(vector<int> &nums, vector<vector<int>> &res, vector<int> &path, int start)
{
    res.push_back(path);
    for (int i = start; i < nums.size(); ++i)
    {
        path.push_back(nums[i]);
        dfs(nums, res, path, i + 1);
        path.pop_back(); // 回溯撤销
    }
}
