/* course_db.h — 统一数据库接口（多态/适配器模式）
 * 提供统一的函数指针接口，底层可以用链表、AVL 树或哈希表实现
 * 上层业务代码无需关心底层数据结构，通过函数指针调用 */

#ifndef COURSE_DB_H
#define COURSE_DB_H

#include "model.h"

/* 存储类型标识常量 */
#define DB_TYPE_LIST  0      /* 双向链表 */
#define DB_TYPE_AVL   1      /* AVL 平衡树 */
#define DB_TYPE_HASH  2      /* 哈希表 */

/* 统一数据库接口：通过函数指针实现多态
 * db 指向底层数据结构（DLinkedList / AVLTree / HashMap） */
typedef struct {
    void *db;                 /* 指向底层数据结构的指针 */
    int  type;                /* 存储类型标识（DB_TYPE_xxx） */

    /* 插入记录，返回 1 成功 / 0 失败（主键重复） */
    int  (*insert)(void *db, const CourseRecord *rec);

    /* 删除记录，返回 1 成功 / 0 未找到 */
    int  (*delete)(void *db, const char *sid, const char *cid);

    /* 修改成绩，返回 1 成功 / 0 未找到 */
    int  (*update)(void *db, const char *sid, const char *cid, int score);

    /* 精确查找，找到后将记录写入 out，返回 1/0 */
    int  (*find_by_id)(void *db, const char *sid, const char *cid, CourseRecord *out);

    /* 按姓名模糊/精确查找 */
    int  (*find_by_name)(void *db, const char *name, int fuzzy,
                          CourseRecord ***out, int *out_count);

    /* 按课程名称模糊/精确查找 */
    int  (*find_by_course)(void *db, const char *course, int fuzzy,
                           CourseRecord ***out, int *out_count);

    /* 按学院精确查找 */
    int  (*find_by_college)(void *db, const char *college,
                            CourseRecord ***out, int *out_count);

    /* 遍历全部记录 */
    int  (*traverse)(void *db, CourseRecord ***out, int *out_count);

    /* 销毁底层数据结构 */
    void (*destroy)(void *db);

    /* 获取当前记录数量 */
    int  (*get_size)(void *db);
} CourseDB;

/* 创建使用链表的 CourseDB */
CourseDB* coursedb_create_list(void);

/* 创建使用 AVL 树的 CourseDB */
CourseDB* coursedb_create_avl(void);

/* 创建使用哈希表的 CourseDB，capacity 为初始容量 */
CourseDB* coursedb_create_hash(int capacity);

/* 根据类型参数创建对应的 CourseDB（工厂函数） */
CourseDB* coursedb_create(int type, int hash_capacity);

#endif  /* COURSE_DB_H */
