/* hashmap.c — 哈希表实现
 * 使用 BKDR 哈希算法计算键的哈希值
 * 链地址法（拉链法）解决哈希冲突
 * 负载因子超过 0.75 时自动翻倍扩容并 rehash */

#include "hashmap.h"
#include <stdio.h>      /* printf */
#include <stdlib.h>     /* malloc, free, calloc, realloc */
#include <string.h>     /* strcmp, strcpy, strstr */

/* BKDR 哈希函数：经典的字符串哈希算法
 * seed=131 是一个经验值，分布均匀、冲突率低
 * 遍历每个字符：hash = hash * 131 + 当前字符 */
static unsigned int bkdr_hash(const char *key) {
    unsigned int seed = 131;             /* 乘数种子 */
    unsigned int hash = 0;               /* 哈希值初始为 0 */
    while (*key)                         /* 遍历字符串每个字符直到 '\0' */
        hash = hash * seed + (*key++);   /* hash = hash*131 + 当前字符ASCII */
    return hash;                         /* 返回最终哈希值 */
}

/* 创建新哈希节点：分配内存，拷贝键和记录数据 */
static HashNode* new_hashnode(const char *key, const CourseRecord *rec) {
    HashNode *n = malloc(sizeof(HashNode));  /* 分配节点内存 */
    if (!n) return NULL;                       /* 分配失败 */
    if (rec) n->data = *rec;                   /* 拷贝记录数据 */
    else memset(&n->data, 0, sizeof(n->data));
    strncpy(n->key, key, sizeof(n->key) - 1);  /* 拷贝复合键（防溢出） */
    n->key[sizeof(n->key) - 1] = '\0';
    n->next = NULL;                           /* 下一个指针初始化为空 */
    return n;
}

/* 字符串匹配辅助函数：fuzzy=1 模糊子串匹配，fuzzy=0 精确匹配 */
static int match(const char *target, const char *pattern, int fuzzy) {
    if (!target || !pattern) return 0;        /* NULL 防护 */
    if (fuzzy) return strstr(target, pattern) != NULL;  /* 模糊：target 是否包含 pattern */
    return strcmp(target, pattern) == 0;                  /* 精确：完全相等 */
}

/* 扩容重新哈希：容量翻倍，将所有节点重新分配到新桶数组
 * 注意：若新桶数组 calloc 失败，必须保留旧桶以避免数据丢失和 NULL 解引用 */
static void rehash(HashMap *map) {
    int old_cap = map->capacity;              /* 保存旧容量 */
    HashNode **old_buckets = map->buckets;    /* 保存旧桶数组 */
    int new_cap = old_cap * 2;                /* 新容量翻倍 */
    HashNode **new_buckets = calloc(new_cap, sizeof(HashNode*));  /* 新建两倍大小的桶数组 */
    if (!new_buckets) return;                 /* 分配失败：保留旧桶，本次不扩容 */
    map->capacity = new_cap;                  /* 更新容量 */
    map->buckets = new_buckets;               /* 切换到新桶数组 */
    /* 遍历旧桶数组中的每个节点，重新计算哈希并插入新桶 */
    for (int i = 0; i < old_cap; i++) {
        HashNode *cur = old_buckets[i];       /* 当前桶的链表头 */
        while (cur) {
            HashNode *next = cur->next;       /* 保存下一个节点指针 */
            unsigned int idx = bkdr_hash(cur->key) % map->capacity;  /* 重新计算桶索引 */
            cur->next = map->buckets[idx];    /* 头插法插入新桶 */
            map->buckets[idx] = cur;          /* 更新桶头指针 */
            cur = next;                       /* 继续处理下一个 */
        }
    }
    free(old_buckets);                        /* 释放旧桶数组 */
}

/* 创建哈希表：初始化桶数组，最小容量为 64 */
HashMap* hashmap_create(int capacity) {
    HashMap *m = malloc(sizeof(HashMap));                  /* 分配表结构体 */
    if (!m) return NULL;                                   /* 分配失败 */
    m->capacity = capacity > 0 ? capacity : 64;            /* 确保容量至少为 1，默认 64 */
    m->buckets = calloc(m->capacity, sizeof(HashNode*));   /* calloc 确保桶指针初始化为 NULL */
    if (!m->buckets) { free(m); return NULL; }             /* 分配失败 */
    m->size = 0;                                           /* 初始记录数为 0 */
    return m;
}

/* 插入记录：查重后头插法插入；负载因子超限则 rehash */
int hashmap_insert(HashMap *map, const CourseRecord *rec) {
    if (!map || !rec) return 0;                            /* 参数校验 */
    char key[22];                                            /* 复合键缓冲区 */
    make_key(rec->student_id, rec->course_id, key, 22);     /* 构造 "学号_课程编号" */
    unsigned int idx = bkdr_hash(key) % map->capacity;       /* 计算桶索引 */

    /* 查重：遍历当前桶链表，检查是否已存在相同键 */
    HashNode *cur = map->buckets[idx];
    while (cur) {
        if (strcmp(cur->key, key) == 0) return 0;            /* 主键重复，插入失败 */
        cur = cur->next;
    }

    /* 未重复，创建新节点并头插 */
    HashNode *n = new_hashnode(key, rec);                    /* 创建新节点 */
    if (!n) return 0;                                        /* 分配失败 */
    n->next = map->buckets[idx];                             /* 新节点指向原链表头 */
    map->buckets[idx] = n;                                   /* 桶头指向新节点 */
    map->size++;                                             /* 大小加 1 */

    /* 检查负载因子：size / capacity > 0.75 则扩容 */
    if ((float)map->size / map->capacity > 0.75f)
        rehash(map);                                         /* 触发扩容重哈希 */
    return 1;                                                /* 插入成功 */
}

/* 删除记录：遍历对应桶链表，找到后从链表中移除 */
int hashmap_delete(HashMap *map, const char *sid, const char *cid) {
    if (!map || !sid || !cid) return 0;                      /* 参数校验 */
    char key[22];                                            /* 复合键缓冲区 */
    make_key(sid, cid, key, 22);                            /* 构造键 */
    unsigned int idx = bkdr_hash(key) % map->capacity;       /* 计算桶索引 */
    HashNode *cur  = map->buckets[idx];                      /* 当前节点 */
    HashNode *prev = NULL;                                   /* 前驱节点指针 */

    while (cur) {                                            /* 遍历桶链表 */
        if (strcmp(cur->key, key) == 0) {                    /* 找到目标键 */
            if (prev) prev->next = cur->next;                /* 非头节点：跳过 cur */
            else map->buckets[idx] = cur->next;              /* 头节点：更新桶头 */
            free(cur);                                       /* 释放节点 */
            map->size--;                                     /* 大小减 1 */
            return 1;                                        /* 删除成功 */
        }
        prev = cur;                                          /* prev 跟随 cur */
        cur = cur->next;                                     /* 继续下一个 */
    }
    return 0;                                                /* 未找到 */
}

/* 精确查找：O(1) 哈希定位 + O(链表长度) 遍历 */
HashNode* hashmap_find_by_id(HashMap *map, const char *sid, const char *cid) {
    if (!map || !sid || !cid) return NULL;                  /* 参数校验 */
    char key[22];
    make_key(sid, cid, key, 22);                             /* 构造键 */
    unsigned int idx = bkdr_hash(key) % map->capacity;       /* 定位桶 */
    HashNode *cur = map->buckets[idx];                       /* 桶链表头 */
    while (cur) {
        if (strcmp(cur->key, key) == 0) return cur;          /* 找到匹配 */
        cur = cur->next;
    }
    return NULL;                                             /* 未找到 */
}

/* 按姓名查找：因无法哈希定位，需遍历全部桶和节点 */
int hashmap_find_by_name(HashMap *map, const char *name, int fuzzy,
                         CourseRecord ***out, int *out_count) {
    if (out_count) *out_count = 0;
    if (out) *out = NULL;
    if (!map || !name || !out || !out_count) return 0;
    int cap = map->size > 0 ? map->size : 16;                /* 初始容量 */
    *out = malloc(cap * sizeof(CourseRecord*));              /* 分配结果数组 */
    if (!*out) return 0;
    for (int i = 0; i < map->capacity; i++) {                /* 遍历每个桶 */
        HashNode *cur = map->buckets[i];
        while (cur) {                                        /* 遍历桶内链表 */
            if (match(cur->data.name, name, fuzzy)) {        /* 姓名匹配 */
                if (*out_count >= cap) {                     /* 数组不够大则扩容 */
                    cap *= 2;
                    CourseRecord **na = realloc(*out, cap * sizeof(CourseRecord*));
                    if (!na) break;                          /* 扩容失败：中止收集 */
                    *out = na;
                }
                (*out)[(*out_count)++] = &cur->data;         /* 保存记录指针 */
            }
            cur = cur->next;
        }
    }
    return *out_count;
}

/* 按课程名称查找：遍历所有桶，逻辑同上 */
int hashmap_find_by_course(HashMap *map, const char *course, int fuzzy,
                           CourseRecord ***out, int *out_count) {
    if (out_count) *out_count = 0;
    if (out) *out = NULL;
    if (!map || !course || !out || !out_count) return 0;
    int cap = map->size > 0 ? map->size : 16;
    *out = malloc(cap * sizeof(CourseRecord*));
    if (!*out) return 0;
    for (int i = 0; i < map->capacity; i++) {
        HashNode *cur = map->buckets[i];
        while (cur) {
            if (match(cur->data.course_name, course, fuzzy)) {  /* 课程名匹配 */
                if (*out_count >= cap) {
                    cap *= 2;
                    CourseRecord **na = realloc(*out, cap * sizeof(CourseRecord*));
                    if (!na) break;
                    *out = na;
                }
                (*out)[(*out_count)++] = &cur->data;
            }
            cur = cur->next;
        }
    }
    return *out_count;
}

/* 按学院精确查找：遍历所有桶 */
int hashmap_find_by_college(HashMap *map, const char *college,
                            CourseRecord ***out, int *out_count) {
    if (out_count) *out_count = 0;
    if (out) *out = NULL;
    if (!map || !college || !out || !out_count) return 0;
    int cap = map->size > 0 ? map->size : 16;
    *out = malloc(cap * sizeof(CourseRecord*));
    if (!*out) return 0;
    for (int i = 0; i < map->capacity; i++) {
        HashNode *cur = map->buckets[i];
        while (cur) {
            if (strcmp(cur->data.college, college) == 0) {    /* 学院精确匹配 */
                if (*out_count >= cap) {
                    cap *= 2;
                    CourseRecord **na = realloc(*out, cap * sizeof(CourseRecord*));
                    if (!na) break;
                    *out = na;
                }
                (*out)[(*out_count)++] = &cur->data;
            }
            cur = cur->next;
        }
    }
    return *out_count;
}

/* 修改成绩：先精确查找再修改 data.score */
int hashmap_update(HashMap *map, const char *sid, const char *cid, int score) {
    HashNode *n = hashmap_find_by_id(map, sid, cid);   /* 精确查找 */
    if (n) { n->data.score = score; return 1; }        /* 找到则修改 */
    return 0;                                           /* 未找到 */
}

/* 遍历全部记录：遍历所有桶，收集每条记录指针 */
int hashmap_traverse(HashMap *map, CourseRecord ***out, int *out_count) {
    if (out_count) *out_count = 0;
    if (out) *out = NULL;
    if (!map || !out || !out_count) return 0;
    if (map->size == 0) return 0;                           /* 空表直接返回 */
    *out = malloc(map->size * sizeof(CourseRecord*));       /* 分配刚好大小的数组 */
    if (!*out) return 0;                                    /* 分配失败 */
    int idx = 0;
    for (int i = 0; i < map->capacity; i++) {                /* 遍历每个桶 */
        HashNode *cur = map->buckets[i];
        while (cur) {
            (*out)[idx++] = &cur->data;                      /* 收集记录指针 */
            cur = cur->next;
        }
    }
    *out_count = idx;                                        /* 实际收集数量 */
    return idx;
}

/* 销毁哈希表：释放所有节点、桶数组和表结构体 */
void hashmap_destroy(HashMap *map) {
    if (!map) return;                            /* NULL 防护 */
    for (int i = 0; i < map->capacity; i++) {    /* 遍历每个桶 */
        HashNode *cur = map->buckets[i];
        while (cur) {                             /* 释放桶内链表所有节点 */
            HashNode *next = cur->next;
            free(cur);
            cur = next;
        }
    }
    free(map->buckets);                           /* 释放桶数组 */
    free(map);                                    /* 释放表结构体 */
}
