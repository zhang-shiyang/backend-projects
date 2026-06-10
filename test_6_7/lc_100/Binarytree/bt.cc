#include <iostream>
#include <vector>
#include <queue>
#include <algorithm>
using namespace std;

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
// 输入：root = [1,null,2,3]
// 输出：[1,3,2]
// 1
//   2
// 3
vector<int> inorderTraversal(TreeNode *root)
{
    vector<int> res;
    fds(root, res);
    return res;
}
void fds(TreeNode *root, vector<int> &res)
{
    if (!root)
        return;
    fds(root->left, res);
    res.push_back(root->val);
    fds(root->right, res);
}

// 2. 二叉树的最大深度
// 输入：root = [3,9,20,null,null,15,7]
// 输出：3
//     3
// 9      20
//      15   7
int maxDepth(TreeNode *root)
{
    if (!root)
        return 0;
    int leftDepth = maxDepth(root->left);
    int rightDepth = maxDepth(root->right);
    return max(leftDepth, rightDepth) + 1; // 后序
}

// 3. 翻转二叉树
// 输入：root = [4,2,7,1,3,6,9]
// 输出：[4,7,2,9,6,3,1]
//         4                  4
//     2      7     ->    7      2
//   1  3    6  9        9  6   3  1
TreeNode *invertTree(TreeNode *root)
{
    if (!root)
        return root;
    TreeNode *temp = root->left; // 2
    root->left = root->right;    // 4->7
    root->right = temp;          // 4->2
    invertTree(root->left);
    invertTree(root->right); // 前序
    return root;
}

// 4. 对称二叉树
// 输入：root = [1,2,2,3,4,4,3]
// 输出：true
//       1
//   2       2
// 3   4   4   3

bool isSymmetric(TreeNode *root)
{
    if (!root)
        return true;
    return isMirror(root->left, root->right);
}
bool isMirror(TreeNode *A, TreeNode *B)
{
    if (A == nullptr && B == nullptr)
        return true;
    if (A == nullptr || B == nullptr)
        return false;
    // AB值相等, 且A左和B右、A右和B左分别镜像
    return (A->val == B->val && isMirror(A->left, B->right) && isMirror(A->right, B->left));
}

// 5. 二叉树的直径
// 输入：root = [1,2,3,4,5]
// 输出：3
// 解释：3 ，取路径 [4,2,1,3] 或 [5,2,1,3] 的长度
//       1
//   2      3
// 4   5
int diameterOfBinaryTree(TreeNode *root)
{
    int maxLen = 0;
    dfs(root, maxLen);
    return maxLen;
}
int dfs(TreeNode *root, int &maxLen)
{
    if (!root)
        return 0;
    int leftDepth = dfs(root->left, maxLen);
    int rightDepth = dfs(root->right, maxLen);
    // 更新经过当前节点的直径(左右子树高度之和)
    maxLen = max(maxLen, leftDepth + rightDepth);
    return 1 + max(leftDepth, rightDepth); // 后序
}

// 6. 二叉树的层序遍历
// 输入：root = [3,9,20,null,null,15,7]
// 输出：[[3],[9,20],[15,7]]
//    3
// 9     20
//     15   7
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
        // 遍历当前层
        for (int i = 0; i < levelSize; ++i)
        {
            TreeNode *cur = q.front();
            q.pop();
            levelRes.push_back(cur->val);

            // 左右孩子入队(下一层)
            if (cur->left != nullptr)
                q.push(cur->left);
            if (cur->right != nullptr)
                q.push(cur->right);
        }
        res.push_back(levelRes);
    }
    return res;
}
