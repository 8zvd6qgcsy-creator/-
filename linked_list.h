/* linked_list.h — 双向链表数据结构
 * 带有哨兵头尾节点的双向链表，用于存储选课记录
 * 支持增删改查、遍历和排序操作 */

#ifndef LINKED_LIST_H
#define LINKED_LIST_H

#include "model.h"        /* 引入 CourseRecord 定义 */

/* 双向链表节点：每个节点包含一条选课记录和前后指针 */
typedef struct DListNode {
    CourseRecord data;          /* 节点中存储的选课记录数据 */
    struct DListNode *prev;     /* 指向前一个节点的指针 */
    struct DListNode *next;     /* 指向后一个节点的指针 */
} DListNode;

/* 双向链表结构体：使用哨兵节点简化边界处理 */
typedef struct {
    DListNode *head;   /* 哨兵头节点（不存储实际数据） */
    DListNode *tail;   /* 哨兵尾节点（不存储实际数据） */
    int size;          /* 链表中实际数据的节点数量 */
} DLinkedList;

/* 创建一个空的双向链表，初始化哨兵节点 */
DLinkedList*  list_create(void);

/* 在链表头部插入一条选课记录（头插法，O(1)） */
int           list_insert(DLinkedList *list, const CourseRecord *rec);

/* 根据学号和课程编号删除对应记录 */
int           list_delete(DLinkedList *list, const char *sid, const char *cid);

/* 根据学号和课程编号精确查找，返回节点指针 */
DListNode*    list_find_by_id(DLinkedList *list, const char *sid, const char *cid);

/* 按姓名查找，fuzzy=1 模糊匹配，fuzzy=0 精确匹配
 * out: 输出匹配记录的指针数组，调用者需 free(*out) */
int           list_find_by_name(DLinkedList *list, const char *name, int fuzzy,
                                CourseRecord ***out, int *out_count);

/* 按课程名称查找，fuzzy=1 模糊匹配 */
int           list_find_by_course(DLinkedList *list, const char *course, int fuzzy,
                                  CourseRecord ***out, int *out_count);

/* 按学院名称精确查找 */
int           list_find_by_college(DLinkedList *list, const char *college,
                                   CourseRecord ***out, int *out_count);

/* 修改指定记录的成绩 */
int           list_update(DLinkedList *list, const char *sid, const char *cid, int score);

/* 遍历链表，收集所有记录指针到数组中 */
int           list_traverse(DLinkedList *list, CourseRecord ***out, int *out_count);

/* 冒泡排序：desc=1 降序，desc=0 升序（按成绩排序） */
void          list_sort(DLinkedList *list, int desc);

/* 销毁链表，释放所有节点和链表本身的内存 */
void          list_destroy(DLinkedList *list);

#endif  /* LINKED_LIST_H */
