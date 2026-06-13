#include <iostream>
#include <vector>
#include <algorithm>
#include<unordered_map>
using namespace std;

struct ListNode
{
    int val;
    ListNode *next;
    ListNode(int x) : val(x), next(NULL) {}
};

// 1. 相交链表
// 输入：intersectVal = 8, listA = [4,1,8,4,5], listB = [5,6,1,8,4,5], skipA = 2, skipB = 3
// 输出：Intersected at '8'
// 解释：相交节点的值为 8 （注意，如果两个链表相交则不能为 0）
// 在 A 中，相交节点前有 2 个节点；在 B 中，相交节点前有 3 个节点
ListNode *getIntersectionNode(ListNode *headA, ListNode *headB)
{
    ListNode *pA = headA;
    ListNode *pB = headB;
    while (pA != pB)
    {
        pA = (pA == nullptr) ? headB : pA->next; // a走完切b
        pB = (pB == nullptr) ? headA : pB->next; // b走完切a
    }
    return pA;
}

// 2. 反转链表
// 输入：head = [1,2,3,4,5]
// 输出：[5,4,3,2,1]
ListNode *reverseList(ListNode *head)
{
    ListNode *prev = nullptr;
    ListNode *curr = head;
    while (curr != nullptr)
    {
        ListNode *next = curr->next;
        curr->next = prev;
        prev = curr; // prev前进
        curr = next; // curr前进
    }
    return prev;
}

// 3. 回文链表
// 输入：head = [1,2,2,1]
// 输出：true
bool isPalindrome(ListNode *head)
{
    if (head == nullptr || head->next == nullptr) // 空链表或单节点
        return true;

    // 快慢指针找中点
    ListNode *slow = head;
    ListNode *fast = head;
    while (fast->next != nullptr && fast->next->next != nullptr)
    {
        slow = slow->next;
        fast = fast->next->next;
    }

    // 反转后半段链表
    ListNode *secondHalfHead = reverseList(slow->next);
    ListNode *p1 = head;
    ListNode *p2 = secondHalfHead;

    // 前后逐个对比
    bool result = true;
    while (p2 != nullptr)
    {
        if (p1->val != p2->val)
        {
            result = false;
            break;
        }
        p1 = p1->next;
        p2 = p2->next;
    }
    return result;
}

ListNode *reverseList(ListNode *head)
{
    ListNode *prev = nullptr;
    ListNode *curr = head;
    while (curr != nullptr)
    {
        ListNode *next = curr->next;
        curr->next = prev;
        prev = curr;
        curr = next;
    }
    return prev;
}

// 4. 环形链表
// 输入：head = [3,2,0,-4], pos = 1
// 输出：true
// 解释：链表中有一个环，其尾部连接到第二个节点
bool hasCycle(ListNode *head)
{
    ListNode *slow = head;
    ListNode *fast = head;
    while (fast != nullptr && fast->next != nullptr)
    {
        slow = slow->next;
        fast = fast->next->next;
        if (fast == slow)
            return true;
    }
    return false;
}

// 5. 环形链表 II
// 输入：head = [3,2,0,-4], pos = 1
// 输出：返回索引为 1 的链表节点
// 解释：链表中有一个环，其尾部连接到第二个节点
ListNode *detectCycle(ListNode *head)
{
    ListNode *slow = head;
    ListNode *fast = head;
    while (fast != nullptr && fast->next != nullptr)
    {
        slow = slow->next;
        fast = fast->next->next;
        if (slow == fast)
        {
            // 相遇后再找环入口
            ListNode *p = head;
            ListNode *q = slow;
            while (p != q)
            {
                p = p->next;
                q = q->next;
            }
            return p;
        }
    }
    return nullptr;
}

// 6. 合并两个有序链表
// 输入：l1 = [1,2,4], l2 = [1,3,4]
// 输出：[1,1,2,3,4,4]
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

// 7. 两数相加
// 输入：l1 = [2,4,3], l2 = [5,6,4]
// 输出：[7,0,8]
// 解释：342 + 465 = 807
ListNode *addTwoNumbers(ListNode *l1, ListNode *l2)
{
    ListNode dummy(0);
    ListNode *cur = &dummy;

    int carry = 0; // 进位
    while (l1 != nullptr || l2 != nullptr || carry != 0)
    {
        int x = l1 ? l1->val : 0;
        int y = l2 ? l2->val : 0;
        int sum = x + y + carry;
        carry = sum / 10;
        cur->next = new ListNode(sum % 10);
        cur = cur->next;

        if (l1 != nullptr)
            l1 = l1->next;
        if (l2 != nullptr)
            l2 = l2->next;
    }
    return dummy.next;
}

// 8. 删除链表的倒数第 N 个结点
// 输入：head = [1,2,3,4,5], n = 2
// 输出：[1,2,3,5]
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

// 9. 两两交换链表中的节点
// 输入：head = [1,2,3,4]
// 输出：[2,1,4,3]
ListNode *swapPairs(ListNode *head)
{
    ListNode dummy(0);
    dummy.next = head;

    ListNode *prev = &dummy; // 0
    while (prev->next != nullptr && prev->next->next != nullptr)
    {
        ListNode *cur = prev->next;        // 1
        ListNode *next = prev->next->next; // 2

        prev->next = next;      // 0->2
        cur->next = next->next; // 1->3
        next->next = cur;       // 2->1
        prev = cur;             // prev前进
    }
    return dummy.next;
}

// 10. 排序链表
// 输入：head = [4,2,1,3]
// 输出：[1,2,3,4]
ListNode *sortList(ListNode *head)
{
    if (head == nullptr || head->next == nullptr)
        return head;

    // 快慢指针找中点
    ListNode *slow = head;       // 4
    ListNode *fast = head->next; // 2
    while (fast != nullptr && fast->next != nullptr)
    {
        slow = slow->next;
        fast = fast->next->next;
    }
    ListNode *mid = slow->next; // 1
    slow->next = nullptr;       // 2

    // 递归左右
    ListNode *left = sortList(head);
    ListNode *right = sortList(mid);

    // 合并两个有序链表
    return merge(left, right);
}

ListNode *merge(ListNode *l1, ListNode *l2)
{
    ListNode dummy(0);
    ListNode *cur = &dummy;
    while (l1 && l2)
    {
        if (l1->val < l2->val)
        {
            cur->next = l1;
            l1 = l1->next;
        }
        else
        {
            cur->next = l2;
            l2 = l2->next;
        }
        cur = cur->next;
    }
    cur->next = l1 ? l1 : l2;
    return dummy.next;
}

// LRU 缓存
// 输入
// ["LRUCache", "put", "put", "get", "put", "get", "put", "get", "get", "get"]
// [[2], [1, 1], [2, 2], [1], [3, 3], [2], [4, 4], [1], [3], [4]]
// 输出
// [null, null, null, 1, null, -1, null, -1, 3, 4]

// 解释
// LRUCache lRUCache = new LRUCache(2);
// lRUCache.put(1, 1); // 缓存是 {1=1}
// lRUCache.put(2, 2); // 缓存是 {1=1, 2=2}
// lRUCache.get(1);    // 返回 1
// lRUCache.put(3, 3); // 该操作会使得关键字 2 作废，缓存是 {1=1, 3=3}
// lRUCache.get(2);    // 返回 -1 (未找到)
// lRUCache.put(4, 4); // 该操作会使得关键字 1 作废，缓存是 {4=4, 3=3}
// lRUCache.get(1);    // 返回 -1 (未找到)
// lRUCache.get(3);    // 返回 3
// lRUCache.get(4);    // 返回 4
struct DNode
{
    int key,value;
    DNode* prev;
    DNode* next;
    DNode() :key(0),value(0),prev(nullptr),next(nullptr) {}
    DNode(int _key,int _val):key(_key),value(_val),prev(nullptr),next(nullptr) {}
};

class LRUCache {
public:
    // 初始化缓存
    LRUCache(int capacity) {
        this->capacity=capacity;
        size=0;
        // 创建虚拟头尾哨兵
        head = new DNode();
        tail = new DNode();
        head->next=tail;
        tail->prev=head;
    }
    
    int get(int key) {
        // 1. 哈希表找不到key, 返回-1
        if(!cache.count(key))
            return -1;
        // 2. 找到节点,移到头部,返回值
        DNode* node = cache[key];
        removeToHead(node);
        return node->value;
    }
    
    void put(int key, int value) {
        // 情况1: key已存在
        if(cache.count(key))
        {
            DNode* node = cache[key];
            node->value = value; // 更新值
            removeToHead(node); // 标记为最近使用
        }
        // 情况2: key不存在,新建节点
        else 
        {
            DNode* newnode = new DNode(key,value);
            cache[key]=newnode;
            addToHead(newnode);
            size++;
            // 超过容量,淘汰尾部
            if(size>capacity)
            {
                DNode* del=removeTail();
                cache.erase(del->key); // 哈希表同步删除
                delete del; // 释放内存
                size--;
            }
        }
    }
private:
    // 把节点移动到头部(代表刚被使用)
    void removeToHead(DNode* node)
    {
        removeNode(node);
        addToHead(node);
    }

    // 移除一个节点
    void removeNode(DNode* node)
    {
        node->prev->next=node->next;
        node->next->prev=node->prev;
    }

    // 在头部插入节点
    void addToHead(DNode* node)
    {
        node->prev = head;
        node->next=head->next;
        head->next->prev=node;
        head->next=node;
    }

    // 删除尾部节点(淘汰最久未使用)
    DNode* removeTail()
    {
        DNode* del = tail->prev;
        removeNode(del);
        return del;
    }

private:
    unordered_map<int,DNode*> cache; // key->节点指针
    DNode* head; // 虚拟头(最近使用)
    DNode* tail; // 虚拟尾(最久未用)
    int size; // 当前元素个数
    int capacity; // 缓存容量
};
