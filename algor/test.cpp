#include <iostream>
#include <vector>
#include <unordered_map>
#include <algorithm>
using namespace std;

// 排序
// 1. 快速排序
void quicksort(int arr[], int l, int r)
{
    if (l >= r) // 递归终止
        return;

    // 1. 选最左边为基准key
    int i = l, j = r;
    int key = arr[l];

    // 2. 双指针遍历,小放左,大放右
    while (i < j)
    {
        // 右边找小于key的
        while (i < j && arr[j] >= key)
        {
            j--;
        }
        arr[i] = arr[j];

        // 左边找大于key的
        while (i < j && arr[i] <= key) // 左找大
        {
            i++;
        }
        arr[j] = arr[i];
    }

    // 3. 基准归位
    arr[i] = key;

    // 4. 递归左右
    quicksort(arr, l, i - 1);
    quicksort(arr, i + 1, r);
}

// 2. 归并排序
// 合并两个有序区间[l,mid] 和 [mid+1,r]
void merge(int arr[], int l, int mid, int r, int temp[])
{
    int i = l;       // 左区间起点
    int j = mid + 1; // 右区间起点
    int k = 0;       // 临时数组下标

    // 1. 两个有序数组合并
    while (i <= mid && j <= r)
    {
        if (arr[i] <= arr[j])
            temp[k++] = arr[i++];
        else
            temp[k++] = arr[j++];
    }

    // 2. 处理剩余元素
    while (i <= mid)
        temp[k++] = arr[i++];
    while (j <= r)
        temp[k++] = arr[j++];

    // 3. 拷贝回原数组
    for (i = l, k = 0; i <= r; i++, k++)
        arr[i] = temp[k];
}

// 归并排序主函数
void mergesort(int arr[], int l, int r, int temp[])
{
    if (l >= r) // 递归终止
        return;

    int mid = (l + r) / 2;
    mergesort(arr, l, mid, temp);     // 左排序
    mergesort(arr, mid + 1, r, temp); // 右排序
    merge(arr, l, mid, r, temp);      // 合并
}

int main()
{
    int arr[] = {3, 1, 4, 2, 5};
    int n = sizeof(arr) / sizeof(arr[0]);

    int *temp = new int[n];
    mergesort(arr, 0, n - 1, temp);

    // quicksort(arr, 0, n - 1);
    for (auto e : arr)
        cout << e << " ";

    return 0;
}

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

// 3. 轮转数组
void rotate(vector<int> &nums, int k)
{
    int n = nums.size();
    if (n == 0 || k == 0)
        return;

    k %= n;
    reverse(nums.begin(), nums.end());
    reverse(nums.begin(), nums.begin() + k);
    reverse(nums.begin(), nums.end());
}

// 链表
struct ListNode
{
    int val;
    ListNode *next;
    ListNode() : val(0), next(nullptr) {}
    ListNode(int x) : val(x), next(nullptr) {}
    ListNode(int x, ListNode *next) : val(x), next(next) {}
};


// 1. 反转链表
ListNode *reverseList(ListNode *head)
{
    ListNode *prev = nullptr;
    ListNode *cur = head;
    while(cur!=nullptr)
    {
        ListNode *next = cur->next;
        cur->next = prev;
        prev = cur;
        cur = next;
    }
    return prev;
}

// 2. 环形链表
bool hasCycle(ListNode* head) 
{
    ListNode* slow=head;
    ListNode *fast = head;
}