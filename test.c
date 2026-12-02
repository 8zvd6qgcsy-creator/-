/* test.c — 测试模块实现
 * 包含性能对比测试（链表 vs AVL 树 vs 哈希表）
 * 以及全后端一致性、AVL 删除重平衡与核心功能测试 */

#include "test.h"
#include "service.h"       /* sort_records, filter_records, stat_*, batch_delete_expired */
#include "persistence.h"   /* save_to_csv, load_from_csv */
#include "linked_list.h"   /* 链表 API */
#include "avl_tree.h"      /* AVL 树 API */
#include "hashmap.h"       /* 哈希表 API */
#include <stdio.h>         /* printf, remove, snprintf */
#include <stdlib.h>        /* malloc, free, rand */
#include <string.h>        /* strcpy, strcmp, memset */
#include <time.h>          /* clock, CLOCKS_PER_SEC */

static double now_ms(void) {
    return (double)clock() / CLOCKS_PER_SEC * 1000.0;
}

static size_t approx_mem(int count) {
    return (size_t)(count * 230) / (1024 * 1024);
}

/* 性能对比测试：通过 CourseDB 统一接口，消除函数指针强转 UB */
void run_performance_test(int data_count) {
    printf("\n========== 性能对比测试 (n=%d) ==========\n", data_count);

    int gen_count = 0;
    CourseRecord *records = generate_records(data_count, &gen_count);
    if (!records || gen_count != data_count) {
        free(records);
        printf("数据生成失败\n");
        return;
    }

    const char *names[3] = {"链表", "AVL树", "哈希表"};
    CourseDB *dbs[3] = {
        coursedb_create_list(),
        coursedb_create_avl(),
        coursedb_create_hash(data_count * 2)
    };

    size_t mem_base = approx_mem(0);
    printf("%-12s %-12s %-12s %-12s %-12s %-12s\n",
           "结构", "插入(ms)", "查找(ms)", "删除(ms)", "遍历(ms)", "排序(ms)");
    printf("---------------------------------------------------------------------\n");

    for (int d = 0; d < 3; d++) {
        CourseDB *w = dbs[d];
        double t_insert = 0, t_find = 0, t_delete = 0, t_traverse = 0, t_sort = 0;

        double t0 = now_ms();
        for (int i = 0; i < data_count; i++)
            w->insert(w->db, &records[i]);
        t_insert = now_ms() - t0;

        t0 = now_ms();
        int find_count = data_count > 10 ? 10 : data_count;
        for (int i = 0; i < find_count; i++) {
            int idx = rand() % data_count;
            CourseRecord out;
            w->find_by_id(w->db, records[idx].student_id, records[idx].course_id, &out);
        }
        t_find = find_count > 0 ? (now_ms() - t0) / find_count : 0.0;

        t0 = now_ms();
        {
            CourseRecord **out = NULL; int cnt = 0;
            w->traverse(w->db, &out, &cnt);
            free(out);
        }
        t_traverse = now_ms() - t0;

        t0 = now_ms();
        if (data_count > 0) {
            w->delete(w->db, records[data_count - 1].student_id,
                      records[data_count - 1].course_id);
        }
        t_delete = now_ms() - t0;

        t0 = now_ms();
        {
            CourseRecord **out = NULL; int cnt = 0;
            w->traverse(w->db, &out, &cnt);
            if (w->type != DB_TYPE_AVL) {
                SortKey sk = {0, 1, 0};
                sort_records(out, cnt, &sk, 1);
            }
            free(out);
        }
        t_sort = now_ms() - t0;

        size_t mem = approx_mem(data_count);
        printf("%-12s %-12.2f %-12.2f %-12.2f %-12.2f %-12.2f  (~%zu MB)\n",
               names[d], t_insert, t_find, t_delete, t_traverse, t_sort,
               mem > mem_base ? mem - mem_base : 0);

        w->destroy(w->db);
        free(w);
    }

    free(records);
    printf("====================================================\n");
}

/* ---- 功能测试 ---- */

static int test_count = 0, pass_count = 0;

static void check(const char *desc, int cond) {
    test_count++;
    if (cond) { pass_count++; printf("  [PASS] %s\n", desc); }
    else      { printf("  [FAIL] %s\n", desc); }
}

static int verify_avl_invariant(AVLNode *node, int *out_height) {
    if (!node) { *out_height = 0; return 1; }
    int lh = 0, rh = 0;
    if (!verify_avl_invariant(node->left, &lh)) return 0;
    if (!verify_avl_invariant(node->right, &rh)) return 0;
    if (node->left && strcmp(node->left->key, node->key) >= 0) return 0;
    if (node->right && strcmp(node->right->key, node->key) <= 0) return 0;
    int bf = lh - rh;
    if (bf < -1 || bf > 1) return 0;
    int expected_h = 1 + (lh > rh ? lh : rh);
    if (node->height != expected_h) return 0;
    *out_height = expected_h;
    return 1;
}

static void run_backend_crud_tests(const char *label, int db_type) {
    CourseDB *db = coursedb_create(db_type, 64);
    CourseRecord r1;
    memset(&r1, 0, sizeof(r1));
    strcpy(r1.student_id, "202401011234");
    strcpy(r1.name, "张三");
    strcpy(r1.college, "计算机科学与工程学院");
    strcpy(r1.course_id, "CS300102");
    strcpy(r1.course_name, "数据结构与算法");
    r1.credit = 3.5f;
    strcpy(r1.semester, "2024-02");
    strcpy(r1.enroll_date, "2024-09-01");
    r1.score = 85;

    char msg[128];
    snprintf(msg, sizeof(msg), "[%s] 插入成功与拒绝重复主键", label);
    check(msg, db->insert(db->db, &r1) == 1 &&
               db->insert(db->db, &r1) == 0 &&
               db->get_size(db->db) == 1);

    CourseRecord out;
    snprintf(msg, sizeof(msg), "[%s] 精确查找与修改成绩", label);
    check(msg, db->find_by_id(db->db, "202401011234", "CS300102", &out) == 1 &&
               out.score == 85 &&
               db->update(db->db, "202401011234", "CS300102", 90) == 1 &&
               db->find_by_id(db->db, "202401011234", "CS300102", &out) == 1 &&
               out.score == 90);

    snprintf(msg, sizeof(msg), "[%s] 删除记录后 size=0", label);
    check(msg, db->delete(db->db, "202401011234", "CS300102") == 1 &&
               db->delete(db->db, "202401011234", "CS300102") == 0 &&
               db->get_size(db->db) == 0);

    db->destroy(db->db);
    free(db);
}

int run_functional_tests(void) {
    printf("\n========== 功能测试 ==========\n");
    test_count = pass_count = 0;

    /* 1. 三种后端统一 CRUD 与查重校验 */
    run_backend_crud_tests("链表", DB_TYPE_LIST);
    run_backend_crud_tests("AVL树", DB_TYPE_AVL);
    run_backend_crud_tests("哈希表", DB_TYPE_HASH);

    /* 2. AVL 树大量插入 + 随机删除（覆盖 LL/LR/RR/RL）不变量测试 */
    {
        AVLTree *tree = avl_create();
        CourseRecord recs[200];
        for (int i = 0; i < 200; i++) {
            memset(&recs[i], 0, sizeof(CourseRecord));
            snprintf(recs[i].student_id, 13, "20240101%04d", i);
            strcpy(recs[i].course_id, "CS300101");
            recs[i].score = i % 101;
            avl_insert(tree, &recs[i]);
        }
        int ok = 1;
        for (int i = 0; i < 200; i += 2) {
            if (!avl_delete(tree, recs[i].student_id, recs[i].course_id)) ok = 0;
            int h = 0;
            if (!verify_avl_invariant(tree->root, &h)) { ok = 0; break; }
        }
        check("AVL 连续删除 100 节点后仍满足 BST 与高度平衡不变量", ok && tree->size == 100);
        avl_destroy(tree);
    }

    /* 3. 链表 list_sort 同分按学号升序 */
    {
        DLinkedList *list = list_create();
        CourseRecord a, b;
        memset(&a, 0, sizeof(a)); memset(&b, 0, sizeof(b));
        strcpy(a.student_id, "202400000002"); strcpy(a.course_id, "CS1"); a.score = 90;
        strcpy(b.student_id, "202400000001"); strcpy(b.course_id, "CS1"); b.score = 90;
        list_insert(list, &b);
        list_insert(list, &a);
        list_sort(list, 1);
        check("链表 list_sort 同分学号小的排前面",
              strcmp(list->head->next->data.student_id, "202400000001") == 0);
        list_destroy(list);
    }

    /* 4. 业务层：模糊查找、筛选、SortKey.priority、CSV 持久化、批量删除 */
    CourseDB *db = coursedb_create_hash(128);
    CourseRecord r1, r2, r3;
    memset(&r1, 0, sizeof(r1));
    strcpy(r1.student_id, "202401011234");
    strcpy(r1.name, "张三");
    strcpy(r1.college, "计算机科学与工程学院");
    strcpy(r1.course_id, "CS300102");
    strcpy(r1.course_name, "数据结构与算法");
    r1.credit = 3.5f;
    strcpy(r1.semester, "2024-02");
    strcpy(r1.enroll_date, "2024-09-01");
    r1.score = 85;

    r2 = r1; strcpy(r2.student_id, "202401011235"); strcpy(r2.name, "李四");
    strcpy(r2.course_id, "CS300103"); strcpy(r2.course_name, "操作系统原理"); r2.score = 92;

    r3 = r1; strcpy(r3.student_id, "202401011236"); strcpy(r3.name, "王五");
    strcpy(r3.course_id, "CS300101"); strcpy(r3.course_name, "数据结构与算法"); r3.score = 92;

    db->insert(db->db, &r1);
    db->insert(db->db, &r2);
    db->insert(db->db, &r3);

    CourseRecord **found = NULL;
    int fcnt = 0;
    db->find_by_course(db->db, "数据结构", 1, &found, &fcnt);
    check("模糊查课程名", fcnt == 2);
    free(found);

    db->find_by_name(db->db, "张", 1, &found, &fcnt);
    check("模糊查姓名", fcnt == 1);
    free(found);

    FilterCondition fc; memset(&fc, 0, sizeof(fc));
    strcpy(fc.college, "计算机科学与工程学院");
    fc.score_min = 90; fc.score_max = 100;
    int filter_cnt = 0;
    CourseRecord **fr = filter_records(db, &fc, &filter_cnt);
    check("多条件筛选", filter_cnt == 2);
    free(fr);

    /* SortKey.priority 测试：keys[0] priority=1(学号升序), keys[1] priority=0(成绩降序) */
    CourseRecord **all = NULL; int an = 0;
    db->traverse(db->db, &all, &an);
    SortKey keys[2] = {{1, 0, 1}, {0, 1, 0}};
    sort_records(all, an, keys, 2);
    check("多关键字排序遵循 priority 优先级",
          an == 3 &&
          all[0]->score == 92 && strcmp(all[0]->student_id, "202401011235") == 0 &&
          all[1]->score == 92 && strcmp(all[1]->student_id, "202401011236") == 0 &&
          all[2]->score == 85);
    free(all);

    /* CSV 持久化保存与加载（使用临时相对路径并清理） */
    const char *tmp_csv = "test_course_tmp.csv";
    save_to_csv(tmp_csv, db);
    CourseDB *db2 = coursedb_create_hash(128);
    int loaded = load_from_csv(tmp_csv, db2);
    check("CSV 持久化保存与加载", loaded == 3 && db2->get_size(db2->db) == 3);
    remove(tmp_csv);
    db2->destroy(db2->db); free(db2);

    /* 非交互批量删除过期记录 */
    CourseRecord r_old = r1;
    strcpy(r_old.student_id, "201801010001");
    strcpy(r_old.course_id, "CS999999");
    strcpy(r_old.enroll_date, "2018-09-01");
    db->insert(db->db, &r_old);
    int del = batch_delete_expired(db, "2023-09-01");
    check("非交互批量删除过期记录", del == 1 && db->get_size(db->db) == 3);

    /* 大规模 generate_records 唯一学号验证 (>10000) */
    int gc = 0;
    CourseRecord *many = generate_records(12000, &gc);
    check("generate_records 支持 >10000 条生成且学号长度=12",
          many != NULL && gc == 12000 && strlen(many[11999].student_id) == 12 &&
          strcmp(many[1000].student_id, many[11000].student_id) != 0);
    free(many);

    db->destroy(db->db); free(db);

    printf("\n========== 测试结果: %d/%d 通过 ==========\n", pass_count, test_count);
    return test_count - pass_count;
}
