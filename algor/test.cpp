#include <iostream>
#include <vector>
#include <unordered_map>
#include <algorithm>
#include <queue>
#include <cstdio>
#include <cstring>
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
// vector<vector<string>> groupAnagrams(vector<string> &strs)
// {
//     unordered_map<string, vector<string>> mp; // 排序后字符串:异味词列表
//     for (string s : strs)
//     {
//         string key = s; // 排序后字符串
//         sort(key.begin(), key.end());
//         mp[key].push_back(s);
//     }

//     vector<vector<string>> res;
//     for (auto &e : mp)
//     {
//         res.push_back(e.second);
//     }
//     return res;
// }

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
    reverse(nums.begin() + k, nums.end());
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
    while (cur != nullptr)
    {
        ListNode *next = cur->next;
        cur->next = prev;
        prev = cur;
        cur = next;
    }
    return prev;
}

// 2. 环形链表
bool hasCycle(ListNode *head)
{
    ListNode *slow = head;
    ListNode *fast = head;
    while (fast != nullptr && fast->next != nullptr)
    {
        slow = slow->next;
        fast = fast->next->next;
        if (fast == slow)
        {
            return true;
        }
    }
    return false;
}

// 3. 相交链表
ListNode *getIntersectionNode(ListNode *headA, ListNode *headB)
{
    ListNode *pa = headA;
    ListNode *pb = headB;
    while (pa != pb)
    {
        pa = (pa == nullptr) ? headB : pa->next;
        pb = (pb == nullptr) ? headA : pb->next;
    }
    return pa;
}

// 4. 合并两个有序链表
ListNode *mergeTwoLists(ListNode *list1, ListNode *list2)
{
    ListNode dummy(0);
    ListNode *cur = &dummy;
    while (list1 != nullptr && list2 != nullptr)
    {
        if (list1->val < list2->val)
        {
            cur->next = list1;
            list1 = list1->next;
        }
        else
        {
            cur->next = list2;
            list2 = list2->next;
        }
        cur = cur->next;
    }

    if (list1 != nullptr)
        cur->next = list1;
    else
        cur->next = list2;

    return dummy.next;
}

// 5. 删除链表倒数第N个节点
ListNode *removeNthFromEnd(ListNode *head, int n)
{
    ListNode dummy(0);
    dummy.next = head;
    ListNode *slow = &dummy;
    ListNode *fast = &dummy;
    for (int i = 0; i < n; i++)
    {
        fast = fast->next;
    }
    while (fast->next != nullptr)
    {
        slow = slow->next;
        fast = fast->next;
    }
    ListNode *del = slow->next;
    slow->next = slow->next->next;
    delete del;

    return dummy.next;
}

// 二叉树
struct TreeNode
{
    int val;
    TreeNode *left;
    TreeNode *right;
    TreeNode() : val(0), left(nullptr), right(nullptr) {}
    TreeNode(int x) : val(x), left(nullptr), right(nullptr) {}
    TreeNode(int x, TreeNode *left, TreeNode *right) : val(x), left(left), right(right) {}
};

// 1. 二叉树的中序遍历
vector<int> inorderTraversal(TreeNode *root)
{
    vector<int> res;
    inorder(root, res);
    return res;
}

void inorder(TreeNode *root, vector<int> &res)
{
    if (!root)
        return;
    inorder(root->left, res);
    res.push_back(root->val);
    inorder(root->right, res);
}

// 2. 二叉树的层序遍历
vector<vector<int>> levelOrder(TreeNode *root)
{
    vector<vector<int>> res;
    if (!root)
        return res;

    queue<TreeNode *> q;
    q.push(root);
    while (!q.empty())
    {
        int levelSize = q.size(); // 当前层的节点数
        vector<int> levelRes;
        for (int i = 0; i < levelSize; i++)
        {
            TreeNode *cur = q.front();
            q.pop();
            levelRes.push_back(cur->val);
            if (cur->left != nullptr)
                q.push(cur->left);
            if (cur->right != nullptr)
                q.push(cur->right);
        }
        res.push_back(levelRes);
    }
    return res;
}

// 3. 二叉树的最大深度
int maxDepth(TreeNode *root)
{
    if (!root)
        return 0;
    int leftDepth = maxDepth(root->left);
    int rightDepth = maxDepth(root->right);
    return max(leftDepth, rightDepth) + 1;
}

// 4. 反转二叉树
TreeNode *invertTree(TreeNode *root)
{
    if (!root)
        return root;
    TreeNode *temp = root->left;
    root->left = root->right;
    root->right = temp;
    invertTree(root->left);
    invertTree(root->right);

    return root;
}

// 5. 对称二叉树
bool isSymmetric(TreeNode *root)
{
    if (!root)
        return true;
    return isMirror(root->left, root->right);
}

bool isMirror(TreeNode *a, TreeNode *b)
{
    if (a == nullptr && b == nullptr)
        return true;
    if (a == nullptr || b == nullptr)
        return false;
    return a->val == b->val && isMirror(a->left, b->right) && isMirror(a->right, b->left);
}

void quicksort(int arr[], int l, int r)
{
    if (l >= r)
        return;

    int i = l, j = r;
    int key = arr[l];

    // 右找小,左找大
    while (i < j)
    {
        while (i < j && arr[j] >= key)
        {
            j--;
        }
        arr[i] = arr[j];

        while (i < j && arr[i] <= key)
        {
            i++;
        }
        arr[j] = arr[i];
    }
    arr[i] = key;
    quicksort(arr, l, i - 1);
    quicksort(arr, i + 1, r);
}

// [l,mid] [mid+1,r] 合并两个有序数组
void merge(int arr[], int l, int mid, int r, int temp[])
{
    int i = l;
    int j = mid + 1;
    int k = 0;
    while (i <= mid && j <= r)
    {
        if (arr[i] <= arr[j])
            temp[k++] = arr[i++];
        else
            temp[k++] = arr[j++];
    }

    while (i <= mid)
        temp[k++] = arr[i++];
    while (j <= r)
        temp[k++] = arr[j++];

    for (int i = l, k = 0; i <= r; i++, k++)
        arr[i] = temp[k];
}

void mergesort(int arr[], int l, int r, int temp[])
{
    if (l >= r)
        return;
    int mid = (l + r) / 2;
    mergesort(arr, l, mid, temp);
    mergesort(arr, mid + 1, r, temp);
    merge(arr, l, mid, r, temp);
}

class string
{
public:
    string(const char *str = "")
    {
        _size = strlen(str);
        _capacity = _size;
        _str = new char[_capacity + 1];
        strcpy(_str, str);
    }

    void swap(string& s)
    {
        std::swap(_str, s._str);
        std::swap(_size, s._size);
        std::swap(_capacity, s._capacity);
    }

    string(const string& s)
    {
        string tmp(s._str);
        swap(tmp);
    }

    string& operator=(string tmp)
    {
        swap(tmp);
        return *this;
    }

    ~string()
    {
        delete[] _str;
        _str = nullptr;
        _size = _capacity = 0;
    }

private:
    char *_str;
    int _size;
    int _capacity;
};


aaa