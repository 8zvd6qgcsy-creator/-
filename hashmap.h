/* hashmap.h — 哈希表数据结构
 * 基于链地址法（拉链法）解决哈希冲突
 * 使用 BKDR 哈希算法，负载因子超过 0.75 时自动扩容 */

#ifndef HASHMAP_H
#define HASHMAP_H

#include "model.h"

/* 哈希表节点：包含选课记录、复合键和指向下一个节点的指针（链表解决冲突） */
typedef struct HashNode {
    CourseRecord data;          /* 存储的选课记录 */
    char key[22];               /* 复合主键 "学号_课程编号"，最长 12+1+8+1 */
    struct HashNode *next;      /* 指向同一桶中下一个节点的指针（拉链法） */
} HashNode;

/* 哈希表结构体 */
typedef struct {
    HashNode **buckets;         /* 桶数组，每个桶是一个链表的头指针 */
    int capacity;               /* 桶的数量（容量） */
    int size;                   /* 当前存储的记录数量 */
} HashMap;

/* 创建哈希表，capacity 为初始桶数（至少为 1，默认 64） */
HashMap*   hashmap_create(int capacity);

/* 插入选课记录，自动查重（主键重复返回 0） */
int        hashmap_insert(HashMap *map, const CourseRecord *rec);

/* 根据学号和课程编号删除记录 */
int        hashmap_delete(HashMap *map, const char *sid, const char *cid);

/* 根据学号和课程编号精确查找，返回节点指针 */
HashNode*  hashmap_find_by_id(HashMap *map, const char *sid, const char *cid);

/* 按姓名查找，fuzzy=1 模糊匹配（遍历所有桶） */
int        hashmap_find_by_name(HashMap *map, const char *name, int fuzzy,
                                CourseRecord ***out, int *out_count);

/* 按课程名称查找，fuzzy=1 模糊匹配 */
int        hashmap_find_by_course(HashMap *map, const char *course, int fuzzy,
                                  CourseRecord ***out, int *out_count);

/* 按学院精确查找 */
int        hashmap_find_by_college(HashMap *map, const char *college,
                                   CourseRecord ***out, int *out_count);

/* 修改指定记录的成绩 */
int        hashmap_update(HashMap *map, const char *sid, const char *cid, int score);

/* 遍历哈希表，收集所有记录指针到数组中 */
int        hashmap_traverse(HashMap *map, CourseRecord ***out, int *out_count);

/* 销毁哈希表，释放所有节点、桶数组和表结构本身 */
void       hashmap_destroy(HashMap *map);

#endif  /* HASHMAP_H */
