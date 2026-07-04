/* linked_list.c — 双向链表实现
 * 带哨兵头尾节点的双向链表，头插法插入 O(1)
 * 查找/删除需遍历链表 O(n)，排序使用冒泡排序 O(n²) */

#include "linked_list.h"
#include <stdio.h>      /* printf */
#include <stdlib.h>     /* malloc, free */
#include <string.h>     /* strcmp, strstr */

/* 创建新节点：分配内存并拷贝记录数据，前后指针初始化为 NULL */
static DListNode* new_node(const CourseRecord *rec) {
    DListNode *n = malloc(sizeof(DListNode));  /* 分配节点内存 */
    if (!n) return NULL;                        /* 分配失败返回 NULL */
    if (rec) n->data = *rec;                    /* 拷贝记录数据（结构体赋值） */
    else memset(&n->data, 0, sizeof(n->data));  /* 无数据则清零 */
    n->prev = n->next = NULL;                   /* 前后指针初始化为空 */
    return n;
}

/* 姓名匹配辅助函数
 * fuzzy=1：使用 strstr 做子串模糊匹配
 * fuzzy=0：使用 strcmp 做精确比较 */
static int match_name(const char *target, const char *pattern, int fuzzy) {
    if (!target || !pattern) return 0;         /* NULL 防护：不匹配 */
    if (fuzzy) return strstr(target, pattern) != NULL;  /* 模糊：pattern 是否为 target 的子串 */
    return strcmp(target, pattern) == 0;                  /* 精确：两字符串完全相等 */
}

/* 创建空链表：初始化头尾哨兵节点，它们互相指向对方 */
DLinkedList* list_create(void) {
    DLinkedList *list = malloc(sizeof(DLinkedList));    /* 分配链表结构体 */
    if (!list) return NULL;                              /* 分配失败 */
    list->head = new_node(&(CourseRecord){0});           /* 创建哨兵头节点（数据全零） */
    list->tail = new_node(&(CourseRecord){0});           /* 创建哨兵尾节点（数据全零） */
    if (!list->head || !list->tail) {                    /* 哨兵创建失败：清理 */
        free(list->head); free(list->tail); free(list);
        return NULL;
    }
    list->head->next = list->tail;                       /* 头节点后继指向尾节点 */
    list->tail->prev = list->head;                       /* 尾节点前驱指向头节点 */
    list->size = 0;                                      /* 初始大小为 0 */
    return list;
}

/* 头插法插入：新节点放在 head 和第一个数据节点之间，O(1) */
int list_insert(DLinkedList *list, const CourseRecord *rec) {
    if (!list || !rec) return 0;                         /* 参数校验 */
    DListNode *node = new_node(rec);        /* 创建新节点 */
    if (!node) return 0;                    /* 分配失败 */
    node->next = list->head->next;          /* 新节点后继 → 原第一个数据节点 */
    node->prev = list->head;                /* 新节点前驱 → 哨兵头 */
    list->head->next->prev = node;          /* 原第一个数据节点的前驱 → 新节点 */
    list->head->next = node;                /* 哨兵头的后继 → 新节点 */
    list->size++;                           /* 大小加 1 */
    return 1;                               /* 插入成功 */
}

/* 根据学号和课程编号遍历查找并删除节点 */
int list_delete(DLinkedList *list, const char *sid, const char *cid) {
    if (!list || !sid || !cid) return 0;     /* 参数校验 */
    DListNode *cur = list->head->next;      /* 从第一个数据节点开始 */
    while (cur != list->tail) {             /* 遍历直到哨兵尾 */
        if (strcmp(cur->data.student_id, sid) == 0 &&     /* 学号匹配 */
            strcmp(cur->data.course_id, cid) == 0) {      /* 课程编号匹配 */
            cur->prev->next = cur->next;    /* 前一个节点跳过 cur */
            cur->next->prev = cur->prev;    /* 后一个节点跳过 cur */
            free(cur);                      /* 释放节点内存 */
            list->size--;                   /* 大小减 1 */
            return 1;                       /* 删除成功 */
        }
        cur = cur->next;                    /* 继续下一个 */
    }
    return 0;                               /* 未找到 */
}

/* 根据学号和课程编号精确查找，返回节点指针 */
DListNode* list_find_by_id(DLinkedList *list, const char *sid, const char *cid) {
    if (!list || !sid || !cid) return NULL;  /* 参数校验 */
    DListNode *cur = list->head->next;      /* 从第一个数据节点开始 */
    while (cur != list->tail) {             /* 遍历 */
        if (strcmp(cur->data.student_id, sid) == 0 &&     /* 学号匹配 */
            strcmp(cur->data.course_id, cid) == 0)        /* 课程编号匹配 */
            return cur;                     /* 找到，返回节点指针 */
        cur = cur->next;
    }
    return NULL;                            /* 未找到，返回 NULL */
}

/* 按姓名查找：遍历链表，收集匹配的记录指针 */
int list_find_by_name(DLinkedList *list, const char *name, int fuzzy,
                       CourseRecord ***out, int *out_count) {
    if (out_count) *out_count = 0;          /* 初始化计数 */
    if (out) *out = NULL;
    if (!list || !name || !out || !out_count) return 0;  /* 参数校验 */
    int cap = list->size > 0 ? list->size : 16;  /* 预估容量 */
    CourseRecord **result = malloc(cap * sizeof(CourseRecord*));  /* 分配结果数组 */
    if (!result) return 0;                  /* 分配失败 */
    DListNode *cur = list->head->next;
    while (cur != list->tail) {
        if (match_name(cur->data.name, name, fuzzy))      /* 姓名匹配 */
            result[(*out_count)++] = &cur->data;           /* 保存记录指针 */
        cur = cur->next;
    }
    *out = result;                          /* 输出结果数组 */
    return *out_count;                      /* 返回匹配数量 */
}

/* 按课程名称查找：逻辑与按姓名查找类似 */
int list_find_by_course(DLinkedList *list, const char *course, int fuzzy,
                         CourseRecord ***out, int *out_count) {
    if (out_count) *out_count = 0;
    if (out) *out = NULL;
    if (!list || !course || !out || !out_count) return 0;
    int cap = list->size > 0 ? list->size : 16;
    CourseRecord **result = malloc(cap * sizeof(CourseRecord*));
    if (!result) return 0;
    DListNode *cur = list->head->next;
    while (cur != list->tail) {
        if (match_name(cur->data.course_name, course, fuzzy)) /* 课程名匹配 */
            result[(*out_count)++] = &cur->data;
        cur = cur->next;
    }
    *out = result;
    return *out_count;
}

/* 按学院精确查找 */
int list_find_by_college(DLinkedList *list, const char *college,
                          CourseRecord ***out, int *out_count) {
    if (out_count) *out_count = 0;
    if (out) *out = NULL;
    if (!list || !college || !out || !out_count) return 0;
    int cap = list->size > 0 ? list->size : 16;
    CourseRecord **result = malloc(cap * sizeof(CourseRecord*));
    if (!result) return 0;
    DListNode *cur = list->head->next;
    while (cur != list->tail) {
        if (strcmp(cur->data.college, college) == 0)       /* 学院精确匹配 */
            result[(*out_count)++] = &cur->data;
        cur = cur->next;
    }
    *out = result;
    return *out_count;
}

/* 修改成绩：先查找再直接修改 */
int list_update(DLinkedList *list, const char *sid, const char *cid, int score) {
    DListNode *node = list_find_by_id(list, sid, cid);  /* 查找目标节点 */
    if (node) { node->data.score = score; return 1; }   /* 找到则修改并返回成功 */
    return 0;                                            /* 未找到返回失败 */
}

/* 遍历：收集所有数据节点的记录指针 */
int list_traverse(DLinkedList *list, CourseRecord ***out, int *out_count) {
    if (out_count) *out_count = 0;
    if (out) *out = NULL;
    if (!list || !out || !out_count) return 0;   /* 参数校验 */
    if (list->size == 0) return 0;            /* 空链表直接返回 */
    CourseRecord **result = malloc(list->size * sizeof(CourseRecord*));
    if (!result) return 0;                    /* 分配失败 */
    DListNode *cur = list->head->next;
    int i = 0;
    while (cur != list->tail) {
        result[i++] = &cur->data;           /* 收集每个节点的数据指针 */
        cur = cur->next;
    }
    *out = result;
    *out_count = i;
    return i;
}

/* 冒泡排序：对链表节点按成绩排序（交换数据内容，不改变链表结构）
 * desc=1 降序，desc=0 升序；成绩相同时按学号升序排列 */
void list_sort(DLinkedList *list, int desc) {
    if (!list || list->size < 2) return;              /* 少于 2 个节点无需排序 */
    /* 外层循环：每轮确定一个"极值"节点的位置 */
    for (DListNode *i = list->head->next; i != list->tail; i = i->next) {
        DListNode *extreme = i;              /* 记录当前轮次中极值节点 */
        /* 内层循环：在剩余节点中寻找极值 */
        for (DListNode *j = i->next; j != list->tail; j = j->next) {
            int cmp;                         /* 比较结果：>0 表示 j 更"极端" */
            if (desc) {
                /* 降序：分数高的优先，分数相同学号小的优先 */
                cmp = (j->data.score > extreme->data.score) ? 1 :
                      (j->data.score < extreme->data.score) ? -1 :
                      strcmp(j->data.student_id, extreme->data.student_id);
            } else {
                /* 升序：分数低的优先，分数相同学号小的优先 */
                cmp = (j->data.score < extreme->data.score) ? 1 :
                      (j->data.score > extreme->data.score) ? -1 :
                      strcmp(j->data.student_id, extreme->data.student_id);
            }
            if (cmp > 0) extreme = j;        /* 找到更极端的节点 */
        }
        if (extreme != i) {                  /* 如果极值节点不是当前位置 */
            CourseRecord tmp = i->data;      /* 交换两个节点的数据内容 */
            i->data = extreme->data;
            extreme->data = tmp;
        }
    }
}

/* 销毁链表：释放所有节点（包括哨兵）和链表结构体 */
void list_destroy(DLinkedList *list) {
    if (!list) return;                       /* NULL 防护 */
    DListNode *cur = list->head;             /* 从头节点开始 */
    while (cur) {
        DListNode *next = cur->next;         /* 保存下一个节点 */
        free(cur);                           /* 释放当前节点 */
        cur = next;                          /* 移到下一个 */
    }
    free(list);                              /* 释放链表结构体 */
}
