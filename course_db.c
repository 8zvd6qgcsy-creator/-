/* course_db.c — 统一数据库接口实现（适配器模式）
 * 为链表、AVL 树、哈希表三种底层数据结构提供统一函数指针接口
 * 每个适配函数将 void* db 转型为具体的结构体类型后调用对应方法 */

#include "course_db.h"
#include "linked_list.h"    /* DLinkedList API */
#include "avl_tree.h"       /* AVLTree API */
#include "hashmap.h"        /* HashMap API */
#include <stdlib.h>         /* malloc, free */

/* ==================== 链表适配（DB_TYPE_LIST） ==================== */

/* 将 void* 转为 DLinkedList* 并调用 list_insert */
static int l_insert(void *db, const CourseRecord *rec) { return list_insert((DLinkedList*)db, rec); }
/* 将 void* 转为 DLinkedList* 并调用 list_delete */
static int l_delete(void *db, const char *sid, const char *cid) { return list_delete((DLinkedList*)db, sid, cid); }
/* 将 void* 转为 DLinkedList* 并调用 list_update */
static int l_update(void *db, const char *sid, const char *cid, int score) { return list_update((DLinkedList*)db, sid, cid, score); }
/* 精确查找：调用 list_find_by_id 获取节点，将数据拷贝到 out */
static int l_find_by_id(void *db, const char *sid, const char *cid, CourseRecord *out) {
    DListNode *n = list_find_by_id((DLinkedList*)db, sid, cid);  /* 查找节点 */
    if (n) { *out = n->data; return 1; }                          /* 找到则拷贝数据 */
    return 0;
}
static int l_find_by_name(void *db, const char *name, int fuzzy, CourseRecord ***out, int *cnt) { return list_find_by_name((DLinkedList*)db, name, fuzzy, out, cnt); }
static int l_find_by_course(void *db, const char *course, int fuzzy, CourseRecord ***out, int *cnt) { return list_find_by_course((DLinkedList*)db, course, fuzzy, out, cnt); }
static int l_find_by_college(void *db, const char *college, CourseRecord ***out, int *cnt) { return list_find_by_college((DLinkedList*)db, college, out, cnt); }
static int l_traverse(void *db, CourseRecord ***out, int *cnt) { return list_traverse((DLinkedList*)db, out, cnt); }
static void l_destroy(void *db) { list_destroy((DLinkedList*)db); }
/* 直接读取链表结构体的 size 字段 */
static int l_get_size(void *db) { return ((DLinkedList*)db)->size; }

/* 创建链表版本的 CourseDB：分配 CourseDB，设置函数指针 */
CourseDB* coursedb_create_list(void) {
    CourseDB *cdb = malloc(sizeof(CourseDB));       /* 分配 CourseDB 结构体 */
    if (!cdb) return NULL;                          /* 分配失败 */
    cdb->db   = list_create();                      /* 创建底层链表 */
    if (!cdb->db) { free(cdb); return NULL; }       /* 创建失败：清理 */
    cdb->type = DB_TYPE_LIST;                       /* 设置类型标识 */
    cdb->insert        = l_insert;                  /* 绑定插入函数 */
    cdb->delete        = l_delete;                  /* 绑定删除函数 */
    cdb->update        = l_update;                  /* 绑定更新函数 */
    cdb->find_by_id    = l_find_by_id;              /* 绑定精确查找函数 */
    cdb->find_by_name  = l_find_by_name;            /* 绑定按姓名查找函数 */
    cdb->find_by_course= l_find_by_course;          /* 绑定按课程查找函数 */
    cdb->find_by_college=l_find_by_college;         /* 绑定按学院查找函数 */
    cdb->traverse      = l_traverse;                /* 绑定遍历函数 */
    cdb->destroy       = l_destroy;                 /* 绑定销毁函数 */
    cdb->get_size      = l_get_size;                /* 绑定获取大小函数 */
    return cdb;
}

/* ==================== AVL 树适配（DB_TYPE_AVL） ==================== */

/* 将 void* 转为 AVLTree* 调用 avl_insert */
static int a_insert(void *db, const CourseRecord *rec) { return avl_insert((AVLTree*)db, rec); }
static int a_delete(void *db, const char *sid, const char *cid) { return avl_delete((AVLTree*)db, sid, cid); }
static int a_update(void *db, const char *sid, const char *cid, int score) { return avl_update((AVLTree*)db, sid, cid, score); }
/* 精确查找：调用 avl_find_by_id，将节点数据拷贝到 out */
static int a_find_by_id(void *db, const char *sid, const char *cid, CourseRecord *out) {
    AVLNode *n = avl_find_by_id((AVLTree*)db, sid, cid);  /* AVL 二分查找 */
    if (n) { *out = n->data; return 1; }
    return 0;
}
static int a_find_by_name(void *db, const char *name, int fuzzy, CourseRecord ***out, int *cnt) { return avl_find_by_name((AVLTree*)db, name, fuzzy, out, cnt); }
static int a_find_by_course(void *db, const char *course, int fuzzy, CourseRecord ***out, int *cnt) { return avl_find_by_course((AVLTree*)db, course, fuzzy, out, cnt); }
static int a_find_by_college(void *db, const char *college, CourseRecord ***out, int *cnt) { return avl_find_by_college((AVLTree*)db, college, out, cnt); }
static int a_traverse(void *db, CourseRecord ***out, int *cnt) { return avl_traverse((AVLTree*)db, out, cnt); }
static void a_destroy(void *db) { avl_destroy((AVLTree*)db); }
static int a_get_size(void *db) { return ((AVLTree*)db)->size; }

/* 创建 AVL 树版本的 CourseDB */
CourseDB* coursedb_create_avl(void) {
    CourseDB *cdb = malloc(sizeof(CourseDB));
    if (!cdb) return NULL;
    cdb->db   = avl_create();                      /* 创建底层 AVL 树 */
    if (!cdb->db) { free(cdb); return NULL; }
    cdb->type = DB_TYPE_AVL;
    cdb->insert        = a_insert;
    cdb->delete        = a_delete;
    cdb->update        = a_update;
    cdb->find_by_id    = a_find_by_id;
    cdb->find_by_name  = a_find_by_name;
    cdb->find_by_course= a_find_by_course;
    cdb->find_by_college=a_find_by_college;
    cdb->traverse      = a_traverse;
    cdb->destroy       = a_destroy;
    cdb->get_size      = a_get_size;
    return cdb;
}

/* ==================== 哈希表适配（DB_TYPE_HASH） ==================== */

/* 将 void* 转为 HashMap* 调用 hashmap_insert */
static int h_insert(void *db, const CourseRecord *rec) { return hashmap_insert((HashMap*)db, rec); }
static int h_delete(void *db, const char *sid, const char *cid) { return hashmap_delete((HashMap*)db, sid, cid); }
static int h_update(void *db, const char *sid, const char *cid, int score) { return hashmap_update((HashMap*)db, sid, cid, score); }
/* 精确查找：调用 hashmap_find_by_id，O(1) 哈希定位 */
static int h_find_by_id(void *db, const char *sid, const char *cid, CourseRecord *out) {
    HashNode *n = hashmap_find_by_id((HashMap*)db, sid, cid);  /* 哈希查找 */
    if (n) { *out = n->data; return 1; }
    return 0;
}
static int h_find_by_name(void *db, const char *name, int fuzzy, CourseRecord ***out, int *cnt) { return hashmap_find_by_name((HashMap*)db, name, fuzzy, out, cnt); }
static int h_find_by_course(void *db, const char *course, int fuzzy, CourseRecord ***out, int *cnt) { return hashmap_find_by_course((HashMap*)db, course, fuzzy, out, cnt); }
static int h_find_by_college(void *db, const char *college, CourseRecord ***out, int *cnt) { return hashmap_find_by_college((HashMap*)db, college, out, cnt); }
static int h_traverse(void *db, CourseRecord ***out, int *cnt) { return hashmap_traverse((HashMap*)db, out, cnt); }
static void h_destroy(void *db) { hashmap_destroy((HashMap*)db); }
static int h_get_size(void *db) { return ((HashMap*)db)->size; }

/* 创建哈希表版本的 CourseDB */
CourseDB* coursedb_create_hash(int capacity) {
    CourseDB *cdb = malloc(sizeof(CourseDB));
    if (!cdb) return NULL;
    cdb->db   = hashmap_create(capacity);          /* 创建底层哈希表 */
    if (!cdb->db) { free(cdb); return NULL; }
    cdb->type = DB_TYPE_HASH;
    cdb->insert        = h_insert;
    cdb->delete        = h_delete;
    cdb->update        = h_update;
    cdb->find_by_id    = h_find_by_id;
    cdb->find_by_name  = h_find_by_name;
    cdb->find_by_course= h_find_by_course;
    cdb->find_by_college=h_find_by_college;
    cdb->traverse      = h_traverse;
    cdb->destroy       = h_destroy;
    cdb->get_size      = h_get_size;
    return cdb;
}

/* 工厂函数：根据 type 参数创建对应类型的 CourseDB
 * DB_TYPE_LIST   → 链表实现
 * DB_TYPE_AVL    → AVL 树实现
 * DB_TYPE_HASH   → 哈希表实现（默认） */
CourseDB* coursedb_create(int type, int hash_capacity) {
    switch (type) {
        case DB_TYPE_LIST: return coursedb_create_list();            /* 创建链表版 */
        case DB_TYPE_AVL:  return coursedb_create_avl();             /* 创建 AVL 树版 */
        case DB_TYPE_HASH: return coursedb_create_hash(hash_capacity); /* 创建哈希表版 */
        default:           return coursedb_create_hash(64);          /* 默认哈希表，容量 64 */
    }
}
