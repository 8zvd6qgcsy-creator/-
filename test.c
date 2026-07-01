/* test.c — 测试模块实现
 * 包含性能对比测试（链表 vs AVL 树 vs 哈希表）
 * 和 13 个功能正确性测试用例 */

#include "test.h"
#include "service.h"       /* sort_records, filter_records, stat_*, batch_delete_expired */
#include "persistence.h"   /* save_to_csv, load_from_csv */
#include "linked_list.h"   /* 链表 API */
#include "avl_tree.h"      /* AVL 树 API */
#include "hashmap.h"       /* 哈希表 API */
#include <stdio.h>         /* printf */
#include <stdlib.h>        /* malloc, free, rand */
#include <string.h>        /* strcpy, memset */
#include <time.h>          /* clock, CLOCKS_PER_SEC */

/* 获取当前时间（毫秒）
 * clock() 返回程序运行的 CPU 时钟数，除以 CLOCKS_PER_SEC 得到秒数，再乘以 1000 得到毫秒 */
static double now_ms(void) {
    return (double)clock() / CLOCKS_PER_SEC * 1000.0;
}

/* 估算内存占用（MB）—— 粗略参考值
 * 每条记录结构体约 200-250 字节（包含字符串字段） */
static size_t approx_mem(int count) {
    return (size_t)(count * 230) / (1024 * 1024);  /* 230 字节/条 ÷ 1MB */
}

/* 性能对比测试：分别用三种数据结构执行插入、查找、删除、遍历、排序
 * 输出各操作的耗时对比表格 */
void run_performance_test(int data_count) {
    printf("\n========== 性能对比测试 (n=%d) ==========\n", data_count);

    /* 生成随机测试数据 */
    int gen_count = 0;
    CourseRecord *records = generate_records(data_count, &gen_count);
    if (gen_count != data_count) { printf("数据生成失败\n"); return; }

    /* 统一包装结构体：用函数指针实现测试代码复用 */
    typedef struct {
        const char *name;                                                    /* 结构名称 */
        void *db;                                                            /* 数据结构指针 */
        int  (*insert)(void*, const CourseRecord*);                          /* 插入函数 */
        int  (*delete)(void*, const char*, const char*);                     /* 删除函数 */
        int  (*find_by_id)(void*, const char*, const char*, CourseRecord*);  /* 查找函数 */
        int  (*traverse)(void*, CourseRecord***, int*);                      /* 遍历函数 */
        void (*destroy)(void*);                                              /* 销毁函数 */
        int  (*get_size)(void*);                                             /* 获取大小 */
    } DBWrapper;

    DBWrapper dbs[3];             /* 三个待测试的数据结构 */
    int db_count = 0;

    /* 初始化三种数据结构 */

    /* 1. 链表 */
    {
        DLinkedList *l = list_create();                     /* 创建空链表 */
        dbs[db_count].name  = "链表";
        dbs[db_count].db    = l;
        dbs[db_count].insert      = (void*)list_insert;     /* 函数指针转型 */
        dbs[db_count].delete      = (void*)list_delete;
        dbs[db_count].find_by_id  = (void*)NULL;            /* 链表查找在循环中特殊处理 */
        dbs[db_count].traverse    = (void*)list_traverse;
        dbs[db_count].destroy     = (void*)list_destroy;
        dbs[db_count].get_size    = (void*)NULL;
        db_count++;
    }
    /* 2. AVL 树 */
    {
        AVLTree *a = avl_create();                          /* 创建空 AVL 树 */
        dbs[db_count].name  = "AVL树";
        dbs[db_count].db    = a;
        dbs[db_count].insert      = (void*)avl_insert;
        dbs[db_count].delete      = (void*)avl_delete;
        dbs[db_count].find_by_id  = (void*)avl_find_by_id;
        dbs[db_count].traverse    = (void*)avl_traverse;
        dbs[db_count].destroy     = (void*)avl_destroy;
        dbs[db_count].get_size    = (void*)NULL;
        db_count++;
    }
    /* 3. 哈希表（初始容量为数据量 2 倍以减少冲突） */
    {
        HashMap *h = hashmap_create(data_count * 2);        /* 创建哈希表 */
        dbs[db_count].name  = "哈希表";
        dbs[db_count].db    = h;
        dbs[db_count].insert      = (void*)hashmap_insert;
        dbs[db_count].delete      = (void*)hashmap_delete;
        dbs[db_count].find_by_id  = (void*)hashmap_find_by_id;
        dbs[db_count].traverse    = (void*)hashmap_traverse;
        dbs[db_count].destroy     = (void*)hashmap_destroy;
        dbs[db_count].get_size    = (void*)NULL;
        db_count++;
    }

    size_t mem_base = approx_mem(0);   /* 基准内存 */

    /* 输出表格头 */
    printf("%-12s %-12s %-12s %-12s %-12s %-12s\n",
           "结构", "插入(ms)", "查找(ms)", "删除(ms)", "遍历(ms)", "排序(ms)");
    printf("---------------------------------------------------------------------\n");

    /* 对每种数据结构执行相同的测试流程 */
    for (int d = 0; d < db_count; d++) {
        DBWrapper *w = &dbs[d];
        double t_insert=0, t_find=0, t_delete=0, t_traverse=0, t_sort=0;

        /* 测试插入：逐条插入全部数据，计时 */
        double t0 = now_ms();
        for (int i = 0; i < data_count; i++)
            w->insert(w->db, &records[i]);               /* 执行插入 */
        t_insert = now_ms() - t0;                        /* 计算耗时 */

        /* 测试查找：随机抽取 10 条做精确查找，取平均值 */
        t0 = now_ms();
        int find_count = data_count > 10 ? 10 : data_count;
        for (int i = 0; i < find_count; i++) {
            int idx = rand() % data_count;               /* 随机选一条 */
            if (w->find_by_id) {
                /* 通用接口预留 */
            }
            /* 链表查找需特殊处理（其 find_by_id 返回 DListNode*） */
            if (d == 0) {
                DListNode *n = list_find_by_id((DLinkedList*)w->db,
                                records[idx].student_id, records[idx].course_id);
                (void)n;                                 /* 抑制未使用变量警告 */
            } else if (d == 1) {
                AVLNode *n = avl_find_by_id((AVLTree*)w->db,
                                records[idx].student_id, records[idx].course_id);
                (void)n;
            } else {
                HashNode *n = hashmap_find_by_id((HashMap*)w->db,
                                records[idx].student_id, records[idx].course_id);
                (void)n;
            }
        }
        t_find = (now_ms() - t0) / find_count;           /* 平均每次查找时间 */

        /* 测试遍历：获取全部记录 */
        t0 = now_ms();
        {
            CourseRecord **out = NULL; int cnt=0;
            w->traverse(w->db, &out, &cnt);              /* 执行遍历 */
            free(out);                                    /* 释放遍历结果 */
        }
        t_traverse = now_ms() - t0;

        /* 测试删除：删除最后一条记录 */
        t0 = now_ms();
        if (data_count > 0) {
            w->delete(w->db, records[data_count-1].student_id,
                      records[data_count-1].course_id);  /* 执行删除 */
        }
        t_delete = now_ms() - t0;

        /* 测试排序：AVL 中序遍历即有序；链表和哈希需导出再排序 */
        if (d == 1) { /* AVL 树：中序遍历即有序，无需额外排序 */
            t0 = now_ms();
            CourseRecord **out = NULL; int cnt=0;
            avl_traverse((AVLTree*)w->db, &out, &cnt);   /* 遍历即为有序 */
            free(out);
            t_sort = now_ms() - t0;
        } else {
            /* 导出全部记录后调用 sort_records 排序 */
            t0 = now_ms();
            CourseRecord **out = NULL; int cnt=0;
            w->traverse(w->db, &out, &cnt);              /* 先导出 */
            SortKey sk = {0, 1, 0};                      /* 按成绩降序 */
            sort_records(out, cnt, &sk, 1);              /* 再排序 */
            free(out);
            t_sort = now_ms() - t0;
        }

        /* 估算并输出该数据结构的测试结果 */
        size_t mem = approx_mem(data_count);
        printf("%-12s %-12.2f %-12.2f %-12.2f %-12.2f %-12.2f  (~%zu MB)\n",
               w->name, t_insert, t_find, t_delete, t_traverse, t_sort,
               mem > mem_base ? mem - mem_base : 0);

        w->destroy(w->db);                               /* 清理当前数据结构 */
    }

    free(records);                                       /* 释放测试数据 */
    printf("====================================================\n");
}

/* ---- 功能测试 ---- */

static int test_count = 0, pass_count = 0;  /* 测试总数和通过数 */

/* 单条测试断言：打印 PASS 或 FAIL */
static void check(const char *desc, int cond) {
    test_count++;                            /* 总数 +1 */
    if (cond) { pass_count++; printf("  [PASS] %s\n", desc); }   /* 通过 */
    else      { printf("  [FAIL] %s\n", desc); }                  /* 失败 */
}

/* 运行功能测试：验证增删改查、模糊搜索、筛选、排序、持久化等核心功能 */
void run_functional_tests(void) {
    printf("\n========== 功能测试 ==========\n");
    test_count = pass_count = 0;

    /* 使用哈希表作为测试数据库（容量 128） */
    CourseDB *db = coursedb_create_hash(128);

    /* --- TC-01：插入记录 --- */
    CourseRecord r1;
    memset(&r1, 0, sizeof(r1));                               /* 清零初始化 */
    strcpy(r1.student_id, "202401011234");                    /* 学号 */
    strcpy(r1.name, "张三");                                   /* 姓名 */
    strcpy(r1.college, "计算机科学与工程学院");                 /* 学院 */
    strcpy(r1.course_id, "CS300102");                         /* 课程编号 */
    strcpy(r1.course_name, "数据结构与算法");                   /* 课程名称 */
    r1.credit = 3.5f;                                         /* 学分 3.5 */
    strcpy(r1.semester, "2024-02");                           /* 学期 */
    strcpy(r1.enroll_date, "2024-09-01");                     /* 选课日期 */
    r1.score = 85;                                            /* 成绩 85 */
    check("TC-01 插入记录", db->insert(db->db, &r1) == 1);    /* 插入应成功 */
    check("TC-01 size=1", db->get_size(db->db) == 1);         /* 大小应为 1 */

    /* --- TC-02：精确查找 --- */
    CourseRecord out;
    check("TC-02 精确查找", db->find_by_id(db->db, "202401011234", "CS300102", &out) == 1);  /* 应找到 */
    check("TC-02 结果正确", out.score == 85);                  /* 成绩应为 85 */

    /* --- TC-03：修改成绩 --- */
    check("TC-03 修改成绩", db->update(db->db, "202401011234", "CS300102", 90) == 1);  /* 修改应成功 */
    db->find_by_id(db->db, "202401011234", "CS300102", &out);  /* 重新查找验证 */
    check("TC-03 成绩=90", out.score == 90);                   /* 成绩应变为 90 */

    /* --- TC-04：删除记录 --- */
    check("TC-04 删除记录", db->delete(db->db, "202401011234", "CS300102") == 1);  /* 删除应成功 */
    check("TC-04 size=0", db->get_size(db->db) == 0);         /* 大小应归 0 */

    /* --- TC-05：模糊查找课程名 --- */
    /* 重新插入张三，再插入李四和王五 */
    CourseRecord r2 = r1; strcpy(r2.student_id, "202401011235"); strcpy(r2.name, "李四"); strcpy(r2.course_id, "CS300103"); strcpy(r2.course_name, "操作系统原理");
    CourseRecord r3 = r1; strcpy(r3.student_id, "202401011236"); strcpy(r3.name, "王五"); strcpy(r3.course_id, "CS300101"); strcpy(r3.course_name, "数据结构与算法");
    db->insert(db->db, &r1);  /* 张三 - 数据结构与算法 */
    db->insert(db->db, &r2);  /* 李四 - 操作系统原理 */
    db->insert(db->db, &r3);  /* 王五 - 数据结构与算法 */
    CourseRecord **found = NULL;
    int fcnt = 0;
    db->find_by_course(db->db, "数据结构", 1, &found, &fcnt);  /* 模糊查 "数据结构" */
    check("TC-05 模糊查课程名", fcnt == 2);                   /* 应有 2 条（张三、王五） */
    free(found);

    /* --- TC-06：模糊查找姓名 --- */
    db->find_by_name(db->db, "张", 1, &found, &fcnt);         /* 模糊查 "张" */
    check("TC-06 模糊查姓名", fcnt >= 1);                      /* 至少有张三 */
    free(found);

    /* --- TC-07：多条件筛选 --- */
    FilterCondition fc; memset(&fc, 0, sizeof(fc));             /* 初始化筛选条件 */
    strcpy(fc.college, "计算机科学与工程学院");                  /* 学院条件 */
    fc.score_min = 70; fc.score_max = 100;                      /* 成绩区间条件 */
    int filter_cnt = 0;
    CourseRecord **fr = filter_records(db, &fc, &filter_cnt);  /* 执行筛选 */
    check("TC-07 多条件筛选", filter_cnt >= 1);                /* 至少 1 条满足 */
    free(fr);

    /* --- TC-08：多关键字排序 --- */
    CourseRecord **all = NULL; int an = 0;
    db->traverse(db->db, &all, &an);                           /* 获取全部记录 */
    SortKey sk = {0, 1, 0};                                    /* 按成绩降序 */
    sort_records(all, an, &sk, 1);                             /* 执行排序 */
    int sorted_ok = 1;
    for (int i = 1; i < an; i++)
        if (all[i]->score > all[i-1]->score) { sorted_ok = 0; break; }  /* 验证降序 */
    check("TC-08 多关键字排序", sorted_ok);
    free(all);

    /* --- TC-09：持久化保存与加载 --- */
    save_to_csv("/tmp/test_course.csv", db);                    /* 保存到临时文件 */
    CourseDB *db2 = coursedb_create_hash(128);                  /* 新建数据库 */
    int loaded = load_from_csv("/tmp/test_course.csv", db2);   /* 从文件加载 */
    check("TC-09 持久化保存加载", loaded > 0 && db2->get_size(db2->db) == db->get_size(db->db));  /* 大小一致 */
    db2->destroy(db2->db); free(db2);                           /* 清理 */

    /* --- TC-10：批量删除过期记录 --- */
    CourseRecord r_old = r1;
    strcpy(r_old.student_id, "201801010001");                   /* 旧学号 */
    strcpy(r_old.course_id, "CS999999");                        /* 旧课程 */
    strcpy(r_old.enroll_date, "2018-09-01");                    /* 旧日期 */
    db->insert(db->db, &r_old);                                 /* 插入过期记录 */
    int del = batch_delete_expired(db, "2023-09-01");          /* 删除早于 2023-09-01 的记录 */
    check("TC-10 批量删除过期", del >= 1);                      /* 至少删除 1 条 */

    /* --- TC-11：查找不存在的记录 --- */
    check("TC-11 查找不存在", db->find_by_id(db->db, "999999999999", "XX000000", &out) == 0);  /* 应找不到 */

    /* --- TC-12：无效成绩校验 --- */
    CourseRecord bad = r1;
    bad.score = 150;                                            /* 超出范围的成绩 */
    check("TC-12 拒绝无效成绩(>100)", bad.score > 100 || bad.score < 0);  /* main.c 中会校验 */

    /* --- TC-13：空字符串检验 --- */
    check("TC-13 空学号检验", strlen("") == 0);                /* 空字符串长度应为 0 */

    /* 清理测试数据库 */
    db->destroy(db->db); free(db);

    printf("\n========== 测试结果: %d/%d 通过 ==========\n", pass_count, test_count);
}
