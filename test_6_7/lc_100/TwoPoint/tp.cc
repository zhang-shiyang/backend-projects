#include <iostream>
#include <vector>
#include <algorithm>
using namespace std;

// 移动零
// 输入: nums = [0,1,0,3,12]
// 输出: [1,3,12,0,0]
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

// 盛最多水的容器
// 输入：[1,8,6,2,5,4,8,3,7]
// 输出：49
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

// 三数之和
// 输入：nums = [-1,0,1,2,-1,-4]
// 输出：[[-1,-1,2],[-1,0,1]]
// 解释：
// nums[0] + nums[1] + nums[2] = (-1) + 0 + 1 = 0
// nums[1] + nums[2] + nums[4] = 0 + 1 + (-1) = 0
// nums[0] + nums[3] + nums[4] = (-1) + 2 + (-1) = 0
// 不同的三元组是 [-1,0,1] 和 [-1,-1,2]
// 注意，输出的顺序和三元组的顺序并不重要
vector<vector<int>> threeSum(vector<int> &nums)
{
    vector<vector<int>> res;
    sort(nums.begin(), nums.end()); // 先排序[-4 -1 -1 0 1 2]
    int n = nums.size();
    for (int i = 0; i < n; i++) // 固定第一个数nums[i]
    {
        if (i > 0 && nums[i] == nums[i - 1]) // 去重
            continue;
        if (nums[i] > 0) // 减枝
            break;

        // 双指针找-nums[i]
        int left = i + 1;
        int right = n - 1;
        while (left < right)
        {
            int sum = nums[i] + nums[left] + nums[right];
            if (sum == 0)
            {
                res.push_back({nums[i], nums[left], nums[right]});
                while (left < right && nums[left] == nums[left + 1]) // left去重
                    left++;
                while (left < right && nums[right] == nums[right - 1]) // right去重
                    right--;

                left++;
                right--;
            }
            else if (sum < 0)
                left++;
            else
                right--;
        }
    }
    return res;
}

