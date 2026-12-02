/* main.c — 校园选课记录检索与大数据分析系统（主程序）
 * 提供终端菜单式交互界面，支持 16 项功能操作及 --test 非交互测试模式
 * 默认使用哈希表作为底层存储结构
 * 启动时自动加载 data.csv，退出时按用户确认保存 */

#include "model.h"         /* CourseRecord, generate_records, print_record, make_key */
#include "course_db.h"     /* CourseDB, coursedb_create_hash */
#include "persistence.h"   /* load_from_csv, save_to_csv */
#include "service.h"       /* filter_records, sort_records, stat_*, batch_delete_expired */
#include "test.h"          /* run_performance_test, run_functional_tests */
#include <stdio.h>         /* printf, scanf, getchar, fgets */
#include <stdlib.h>        /* srand, rand */
#include <string.h>        /* strlen, strchr, strcmp */
#include <time.h>          /* time, NULL */

/* ---- 输入辅助函数 ---- */

static void clear_input(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

/* 读取整数并在 [min, max] 范围内校验；遇到 EOF 时返回 min - 1 */
static int read_int(const char *prompt, int min, int max) {
    int val = 0;
    while (1) {
        printf("%s", prompt);
        int rc = scanf("%d", &val);
        if (rc == EOF) return min - 1;
        clear_input();
        if (rc == 1 && val >= min && val <= max) return val;
        printf("输入无效，请重新输入 (%d-%d)。\n", min, max);
    }
}

static int read_yes_no(const char *prompt, int def) {
    int val = def;
    printf("%s", prompt);
    if (scanf("%d", &val) != 1) val = def;
    clear_input();
    return val != 0;
}

/* 读取一行字符串，自动去除末尾换行符并在超长时清空剩余缓冲区 */
static void read_str(const char *prompt, char *buf, int size) {
    printf("%s", prompt);
    if (!fgets(buf, size, stdin)) { buf[0] = '\0'; return; }
    size_t len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[len - 1] = '\0';
    } else if (len == (size_t)(size - 1)) {
        clear_input();
    }
}

static void print_header(void) {
    printf("%-14s %-6s %-22s %-10s %-22s %5s %-8s %-11s %4s\n",
           "学号", "姓名", "学院", "课程编号", "课程名称", "学分", "学期", "选课日期", "成绩");
    printf("-------------------------------------------------------------------------------------------------\n");
}

static void print_records(CourseRecord **arr, int count) {
    print_header();
    for (int i = 0; i < count; i++)
        print_record(arr[i]);
    printf("共 %d 条记录\n", count);
}

/* ---- 业务操作函数 ---- */

static void do_insert(CourseDB *db) {
    CourseRecord r;
    memset(&r, 0, sizeof(r));

    while (1) {
        read_str("学号(12位): ", r.student_id, 13);
        if (r.student_id[0] == '\0') return;
        if (strlen(r.student_id) == 12) break;
        printf("学号必须为12位！\n");
    }
    read_str("姓名: ", r.name, 32);
    if (r.name[0] == '\0') { printf("姓名不能为空\n"); return; }
    read_str("学院: ", r.college, 64);
    read_str("课程编号(8位): ", r.course_id, 9);
    if (r.course_id[0] == '\0') { printf("课程编号不能为空\n"); return; }
    read_str("课程名称: ", r.course_name, 64);
    while (1) {
        printf("学分(0.5-10.0): ");
        int rc = scanf("%f", &r.credit);
        clear_input();
        if (rc == EOF) return;
        if (rc == 1 && r.credit >= 0.5f && r.credit <= 10.0f) break;
        printf("学分无效，请输入 0.5 到 10.0 之间的数值。\n");
    }
    read_str("学期(YYYY-0N): ", r.semester, 8);
    read_str("选课日期(YYYY-MM-DD): ", r.enroll_date, 11);
    r.score = read_int("成绩(0-100): ", 0, 100);
    if (r.score < 0) return;

    if (db->insert(db->db, &r))
        printf("[OK] 插入成功，当前共 %d 条记录。\n", db->get_size(db->db));
    else
        printf("[FAIL] 插入失败（可能主键重复）。\n");
}

static void do_delete(CourseDB *db) {
    char sid[13], cid[9];
    read_str("学号: ", sid, 13);
    read_str("课程编号: ", cid, 9);
    if (db->delete(db->db, sid, cid))
        printf("[OK] 删除成功。\n");
    else
        printf("[FAIL] 未找到对应记录。\n");
}

static void do_update(CourseDB *db) {
    char sid[13], cid[9];
    read_str("学号: ", sid, 13);
    read_str("课程编号: ", cid, 9);
    int score = read_int("新成绩(0-100): ", 0, 100);
    if (score < 0) return;
    if (db->update(db->db, sid, cid, score))
        printf("[OK] 修改成功。\n");
    else
        printf("[FAIL] 未找到对应记录。\n");
}

static void do_find_by_id(CourseDB *db) {
    char sid[13], cid[9];
    read_str("学号: ", sid, 13);
    read_str("课程编号: ", cid, 9);
    CourseRecord out;
    if (db->find_by_id(db->db, sid, cid, &out)) {
        print_header();
        print_record(&out);
    } else {
        printf("未找到记录。\n");
    }
}

static void do_find_by_name(CourseDB *db) {
    char name[32];
    read_str("姓名(支持*通配或单字模糊): ", name, 32);
    char *star = strchr(name, '*');
    int fuzzy = (star != NULL || strlen(name) <= 3) ? 1 : 0;
    if (star) {
        /* 剥离通配符 '*' 以支持前缀/子串模糊查找 */
        char *dst = name;
        for (const char *src = name; *src; src++) {
            if (*src != '*') *dst++ = *src;
        }
        *dst = '\0';
    }
    CourseRecord **result = NULL;
    int cnt = 0;
    db->find_by_name(db->db, name, fuzzy, &result, &cnt);
    print_records(result, cnt);
    free(result);
}

static void do_find_by_course(CourseDB *db) {
    char course[64];
    read_str("课程名称(支持模糊): ", course, 64);
    int fuzzy = read_yes_no("模糊匹配？(1=是/0=否): ", 1);
    CourseRecord **result = NULL;
    int cnt = 0;
    db->find_by_course(db->db, course, fuzzy, &result, &cnt);
    print_records(result, cnt);
    free(result);
}

static void do_filter(CourseDB *db) {
    FilterCondition fc;
    memset(&fc, 0, sizeof(fc));
    fc.score_min = -1;
    fc.score_max = 100;
    read_str("课程名称(空=不限): ", fc.course_name, 64);
    if (fc.course_name[0]) {
        fc.course_fuzzy = read_yes_no("模糊匹配？(1=是/0=否): ", 1);
    }
    read_str("学期(空=不限): ", fc.semester, 8);
    printf("成绩区间(格式 min max, -1 -1=不限): ");
    if (scanf("%d %d", &fc.score_min, &fc.score_max) != 2) {
        fc.score_min = -1;
        fc.score_max = 100;
    }
    clear_input();
    read_str("学院(空=不限): ", fc.college, 64);

    int cnt = 0;
    CourseRecord **result = filter_records(db, &fc, &cnt);
    print_records(result, cnt);

    if (cnt > 0 && read_yes_no("导出到文件？(1=是/0=否): ", 0)) {
        char fname[128];
        read_str("文件名: ", fname, 128);
        FILE *fp = fopen(fname, "w");
        if (fp) {
            fprintf(fp, "学号,姓名,学院,课程编号,课程名称,学分,学期,选课日期,成绩\n");
            for (int i = 0; i < cnt; i++) {
                CourseRecord *r = result[i];
                fprintf(fp, "%s,%s,%s,%s,%s,%.1f,%s,%s,%d\n",
                        r->student_id, r->name, r->college,
                        r->course_id, r->course_name, r->credit,
                        r->semester, r->enroll_date, r->score);
            }
            fclose(fp);
            printf("[OK] 已导出到 %s\n", fname);
        }
    }
    free(result);
}

static void do_sort(CourseDB *db) {
    CourseRecord **all = NULL;
    int n = 0;
    db->traverse(db->db, &all, &n);
    if (n == 0) { printf("无数据\n"); return; }

    int key_cnt = read_int("排序关键字数量(1-3): ", 1, 3);
    if (key_cnt < 1) { free(all); return; }
    SortKey keys[3];
    memset(keys, 0, sizeof(keys));
    for (int i = 0; i < key_cnt; i++) {
        printf("第%d个关键字: 0=成绩 1=学号 2=学分 3=选课日期\n", i + 1);
        int field = read_int("字段: ", 0, 3);
        if (field < 0) { free(all); return; }
        keys[i].field = field;
        keys[i].desc = read_yes_no("降序？(1=是/0=否): ", 0);
        keys[i].priority = i;
    }
    sort_records(all, n, keys, key_cnt);
    print_records(all, n);
    free(all);
}

static void do_statistics(CourseDB *db) {
    printf("\n--- 数据统计分析 ---\n");
    printf("1. 每门课程选课人数\n");
    printf("2. 每位学生选课门数与总学分\n");
    printf("3. 各学院选课人数分布\n");
    printf("4. 按学期统计\n");
    printf("5. 成绩分布统计\n");
    printf("6. 全部统计\n");
    int ch = read_int("选择: ", 1, 6);
    switch (ch) {
        case 1: stat_course_enrollment(db); break;
        case 2: stat_student_courses(db); break;
        case 3: stat_college_distribution(db); break;
        case 4: stat_semester_distribution(db); break;
        case 5: stat_score_distribution(db); break;
        case 6:
            stat_course_enrollment(db);
            stat_student_courses(db);
            stat_college_distribution(db);
            stat_semester_distribution(db);
            stat_score_distribution(db);
            break;
    }
}

static void do_batch_delete(CourseDB *db) {
    const char *cutoff = "2023-09-01";
    printf("基准日期 2026-09-01，将删除选课日期早于 %s 的记录。\n", cutoff);
    if (!read_yes_no("确认批量删除？(1=是/0=否): ", 0)) {
        printf("取消删除。\n");
        return;
    }
    int deleted = batch_delete_expired(db, cutoff);
    if (deleted == 0) printf("无过期记录。\n");
    else printf("[OK] 已删除 %d 条过期记录。\n", deleted);
}

static void show_menu(void) {
    printf("\n");
    printf("╔══════════════════════════════════════════════╗\n");
    printf("║   校园选课记录检索与大数据分析系统           ║\n");
    printf("╠══════════════════════════════════════════════╣\n");
    printf("║  1. 插入选课记录        2. 删除选课记录     ║\n");
    printf("║  3. 修改成绩            4. 精确查找         ║\n");
    printf("║  5. 按姓名查找          6. 按课程查找       ║\n");
    printf("║  7. 多条件筛选          8. 多关键字排序     ║\n");
    printf("║  9. 数据统计分析       10. 批量删除过期记录 ║\n");
    printf("║ 11. 显示全部记录       12. 生成测试数据     ║\n");
    printf("║ 13. 从CSV加载          14. 保存到CSV        ║\n");
    printf("║ 15. 性能测试           16. 功能测试         ║\n");
    printf("║  0. 退出                                      ║\n");
    printf("╚══════════════════════════════════════════════╝\n");
}

int main(int argc, char **argv) {
    srand((unsigned)time(NULL));

    if (argc > 1 && strcmp(argv[1], "--test") == 0) {
        return run_functional_tests() == 0 ? 0 : 1;
    }

    CourseDB *db = coursedb_create_hash(1024);
    printf("尝试加载默认数据文件 data.csv ...\n");
    load_from_csv("data.csv", db);

    int running = 1;
    int save_on_exit = 0;
    while (running) {
        show_menu();
        int ch = read_int("请选择: ", 0, 16);
        if (ch < 0) break;

        switch (ch) {
            case 0:
                save_on_exit = read_yes_no("是否保存数据后再退出？(1=是/0=否): ", 1);
                running = 0;
                break;
            case 1:  do_insert(db); break;
            case 2:  do_delete(db); break;
            case 3:  do_update(db); break;
            case 4:  do_find_by_id(db); break;
            case 5:  do_find_by_name(db); break;
            case 6:  do_find_by_course(db); break;
            case 7:  do_filter(db); break;
            case 8:  do_sort(db); break;
            case 9:  do_statistics(db); break;
            case 10: do_batch_delete(db); break;
            case 11: {
                CourseRecord **all = NULL; int n = 0;
                db->traverse(db->db, &all, &n);
                print_records(all, n);
                free(all);
                break;
            }
            case 12: {
                int cnt = read_int("生成记录数量: ", 1, 100000);
                if (cnt > 0) {
                    int gc = 0;
                    CourseRecord *recs = generate_records(cnt, &gc);
                    int inserted = 0;
                    for (int i = 0; i < gc; i++) {
                        if (db->insert(db->db, &recs[i])) inserted++;
                    }
                    printf("[OK] 已生成 %d 条并插入 %d 条记录，当前共 %d 条。\n",
                           gc, inserted, db->get_size(db->db));
                    free(recs);
                }
                break;
            }
            case 13: {
                char fname[128];
                read_str("CSV文件名: ", fname, 128);
                load_from_csv(fname, db);
                break;
            }
            case 14:
                save_to_csv("data.csv", db);
                break;
            case 15: {
                int scale = read_int("选择测试规模: 1=100  2=1000  3=10000: ", 1, 3);
                if (scale >= 1) {
                    int sizes[] = {100, 1000, 10000};
                    run_performance_test(sizes[scale - 1]);
                }
                break;
            }
            case 16:
                run_functional_tests();
                break;
        }
    }

    if (save_on_exit) save_to_csv("data.csv", db);
    db->destroy(db->db);
    free(db);
    printf("再见！\n");
    return 0;
}
