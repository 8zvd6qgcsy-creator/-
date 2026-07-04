/* main.c — 校园选课记录检索与大数据分析系统（主程序）
 * 提供终端菜单式交互界面，支持 16 项功能操作
 * 默认使用哈希表作为底层存储结构
 * 启动时自动加载 data.csv，退出时自动保存 */

#include "model.h"         /* CourseRecord, generate_records, print_record, make_key */
#include "course_db.h"     /* CourseDB, coursedb_create_hash */
#include "persistence.h"   /* load_from_csv, save_to_csv */
#include "service.h"       /* filter_records, sort_records, stat_*, batch_delete_expired */
#include "test.h"          /* run_performance_test, run_functional_tests */
#include <stdio.h>         /* printf, scanf, getchar, fgets */
#include <stdlib.h>        /* srand, rand */
#include <string.h>        /* strlen, strchr */
#include <time.h>          /* time, NULL */

/* ---- 输入辅助函数 ---- */

/* 清空标准输入缓冲区：读取并丢弃直到遇到换行或 EOF
 * 防止残留输入干扰后续 scanf/fgets */
static void clear_input(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);  /* 逐字符读取直到换行符或文件结束 */
}

/* 读取一个整数值，并在 [min, max] 范围内校验
 * 输入不合法时提示重新输入
 * 遇到 EOF（如非交互模式输入结束）时退出程序，避免死循环 */
static int read_int(const char *prompt, int min, int max) {
    int val;
    while (1) {                                    /* 循环直到输入有效 */
        printf("%s", prompt);                      /* 显示提示语 */
        fflush(stdout);
        int ret = scanf("%d", &val);
        if (ret == EOF) {                          /* 输入结束，优雅退出 */
            printf("\n[输入结束] 检测到 EOF，正在退出...\n");
            exit(0);
        }
        if (ret == 1 && val >= min && val <= max) {  /* 成功读入一个整数且在范围内 */
            clear_input();                         /* 清空缓冲区 */
            return val;                            /* 返回有效值 */
        }
        clear_input();                             /* 输入无效，清空缓冲区 */
        printf("输入无效，请重新输入 (%d-%d)。\n", min, max);
    }
}

/* 读取一个浮点数值，并在 [min, max] 范围内校验
 * 输入不合法时提示重新输入
 * 遇到 EOF 时退出程序 */
static float read_float(const char *prompt, float min, float max) {
    float val;
    while (1) {
        printf("%s", prompt);
        fflush(stdout);
        int ret = scanf("%f", &val);
        if (ret == EOF) {
            printf("\n[输入结束] 检测到 EOF，正在退出...\n");
            exit(0);
        }
        if (ret == 1 && val >= min && val <= max) {
            clear_input();
            return val;
        }
        clear_input();
        printf("输入无效，请重新输入 (%.1f-%.1f)。\n", min, max);
    }
}

/* 读取一行字符串，自动去除末尾的换行符
 * 如果读取失败，buf 第一个字符置为 '\0' */
static void read_str(const char *prompt, char *buf, int size) {
    printf("%s", prompt);                          /* 显示提示语 */
    if (!fgets(buf, size, stdin)) { buf[0] = '\0'; return; }  /* fgets 失败则置空 */
    /* 去除 fgets 读入的末尾换行符 */
    size_t len = strlen(buf);
    if (len > 0 && buf[len-1] == '\n') buf[len-1] = '\0';
}

/* 打印表格的表头行（字段名），列宽与 print_record 对齐 */
static void print_header(void) {
    printf("%-14s %-6s %-22s %-10s %-22s %5s %-8s %-11s %4s\n",
           "学号", "姓名", "学院", "课程编号", "课程名称", "学分", "学期", "选课日期", "成绩");
    printf("-------------------------------------------------------------------------------------------------\n");
}

/* 打印记录数组：依次调用 print_header 和 print_record */
static void print_records(CourseRecord **arr, int count) {
    print_header();                                /* 先打印表头 */
    for (int i = 0; i < count; i++)
        print_record(arr[i]);                      /* 逐条打印 */
    printf("共 %d 条记录\n", count);                /* 末尾统计 */
}

/* ---- 业务操作函数 ---- */

/* 1. 插入选课记录：逐个字段交互式输入 */
static void do_insert(CourseDB *db) {
    CourseRecord r;
    memset(&r, 0, sizeof(r));                      /* 清零初始化 */

    while (1) {                                    /* 循环直到输入合法学号 */
        read_str("学号(12位): ", r.student_id, 13);
        if (strlen(r.student_id) == 12) break;     /* 12 位有效 */
        printf("学号必须为12位！\n");
    }
    read_str("姓名: ", r.name, 32);
    if (r.name[0] == '\0') { printf("姓名不能为空\n"); return; }  /* 姓名为空则取消 */
    read_str("学院: ", r.college, 64);
    read_str("课程编号(8位): ", r.course_id, 9);
    read_str("课程名称: ", r.course_name, 64);
    r.credit = read_float("学分(0-10): ", 0.0f, 10.0f);            /* 读取浮点数 */
    read_str("学期(YYYY-0N): ", r.semester, 8);
    read_str("选课日期(YYYY-MM-DD): ", r.enroll_date, 11);
    r.score = read_int("成绩(0-100): ", 0, 100);                    /* 带校验读取成绩 */

    if (db->insert(db->db, &r))                    /* 调用插入接口 */
        printf("[OK] 插入成功，当前共 %d 条记录。\n", db->get_size(db->db));
    else
        printf("[FAIL] 插入失败（可能主键重复）。\n");  /* 主键（学号+课程编号）冲突 */
}

/* 2. 删除选课记录：按学号和课程编号 */
static void do_delete(CourseDB *db) {
    char sid[13], cid[9];
    read_str("学号: ", sid, 13);
    read_str("课程编号: ", cid, 9);
    if (db->delete(db->db, sid, cid))              /* 调用删除接口 */
        printf("[OK] 删除成功。\n");
    else
        printf("[FAIL] 未找到对应记录。\n");
}

/* 3. 修改成绩 */
static void do_update(CourseDB *db) {
    char sid[13], cid[9];
    read_str("学号: ", sid, 13);
    read_str("课程编号: ", cid, 9);
    int score = read_int("新成绩(0-100): ", 0, 100);
    if (db->update(db->db, sid, cid, score))       /* 调用更新接口 */
        printf("[OK] 修改成功。\n");
    else
        printf("[FAIL] 未找到对应记录。\n");
}

/* 4. 精确查找：按学号和课程编号 */
static void do_find_by_id(CourseDB *db) {
    char sid[13], cid[9];
    read_str("学号: ", sid, 13);
    read_str("课程编号: ", cid, 9);
    CourseRecord out;
    if (db->find_by_id(db->db, sid, cid, &out)) {  /* 调用精确查找 */
        print_header();
        print_record(&out);                        /* 打印找到的记录 */
    } else {
        printf("未找到记录。\n");
    }
}

/* 5. 按姓名查找（支持模糊匹配） */
static void do_find_by_name(CourseDB *db) {
    char name[32];
    read_str("姓名(支持模糊): ", name, 32);
    /* 包含通配符 * 或输入太短时自动启用模糊匹配 */
    int fuzzy = (strchr(name, '*') != NULL || strlen(name) < 2) ? 1 : 0;
    CourseRecord **result = NULL;
    int cnt = 0;
    db->find_by_name(db->db, name, fuzzy, &result, &cnt);  /* 按姓名查找 */
    print_records(result, cnt);                              /* 打印结果 */
    free(result);                                            /* 释放结果数组 */
}

/* 6. 按课程名称查找（支持模糊匹配） */
static void do_find_by_course(CourseDB *db) {
    char course[64];
    read_str("课程名称(支持模糊): ", course, 64);
    int fuzzy = read_int("模糊匹配？(1=是/0=否): ", 0, 1);    /* 0/1 选择 */
    CourseRecord **result = NULL;
    int cnt = 0;
    db->find_by_course(db->db, course, fuzzy, &result, &cnt);
    print_records(result, cnt);
    free(result);
}

/* 7. 多条件筛选 */
static void do_filter(CourseDB *db) {
    FilterCondition fc;
    memset(&fc, 0, sizeof(fc));                              /* 清零筛选条件 */
    read_str("课程名称(空=不限): ", fc.course_name, 64);
    if (fc.course_name[0]) {                                 /* 若输入了课程名 */
        fc.course_fuzzy = read_int("模糊匹配？(1=是/0=否): ", 0, 1);
    }
    read_str("学期(空=不限): ", fc.semester, 8);
    fc.score_min = read_int("成绩下限(-1=不限): ", -1, 100);
    fc.score_max = read_int("成绩上限(-1=不限): ", -1, 100);
    read_str("学院(空=不限): ", fc.college, 64);

    int cnt = 0;
    CourseRecord **result = filter_records(db, &fc, &cnt);   /* 执行筛选 */
    print_records(result, cnt);

    /* 如果有结果，询问是否导出到文件 */
    if (cnt > 0) {
        int exp = read_int("导出到文件？(1=是/0=否): ", 0, 1);
        if (exp) {
            char fname[128];
            read_str("文件名: ", fname, 128);
            FILE *fp = fopen(fname, "w");                     /* 创建文件 */
            if (fp) {
                /* 写入 CSV 表头 */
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
    }
    free(result);
}

/* 8. 多关键字排序 */
static void do_sort(CourseDB *db) {
    CourseRecord **all = NULL;
    int n = 0;
    db->traverse(db->db, &all, &n);                          /* 获取全部记录 */
    if (n == 0) { printf("无数据\n"); return; }

    int key_cnt = read_int("排序关键字数量(1-3): ", 1, 3);    /* 最多 3 个关键字 */
    SortKey keys[3];
    for (int i = 0; i < key_cnt; i++) {
        printf("第%d个关键字: 0=成绩 1=学号 2=学分 3=选课日期\n", i+1);
        keys[i].field = read_int("字段: ", 0, 3);             /* 选择排序字段 */
        keys[i].desc = read_int("降序？(1=是/0=否): ", 0, 1);  /* 选择升降序 */
        keys[i].priority = i;                                 /* 优先级按输入顺序 */
    }
    sort_records(all, n, keys, key_cnt);                      /* 执行多关键字排序 */
    print_records(all, n);                                     /* 打印排序结果 */
    free(all);
}

/* 9. 数据统计分析子菜单 */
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
        case 1: stat_course_enrollment(db); break;            /* 4.1 */
        case 2: stat_student_courses(db); break;              /* 4.2 */
        case 3: stat_college_distribution(db); break;         /* 4.3 */
        case 4: stat_semester_distribution(db); break;        /* 4.4 */
        case 5: stat_score_distribution(db); break;           /* 4.5 */
        case 6:                                               /* 全部统计 */
            stat_course_enrollment(db);
            stat_student_courses(db);
            stat_college_distribution(db);
            stat_semester_distribution(db);
            stat_score_distribution(db);
            break;
    }
}

/* 10. 批量删除过期记录 */
static void do_batch_delete(CourseDB *db) {
    printf("基准日期 2026-09-01，删除选课日期早于 2023-09-01 的记录。\n");
    batch_delete_expired(db, "2023-09-01");                   /* 删除 3 年前的记录 */
}

/* ---- 主菜单 ---- */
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

/* 程序主入口 */
int main(void) {
    srand((unsigned)time(NULL));               /* 用当前时间初始化随机数种子 */

    /* 默认使用哈希表作为主存储结构（容量 1024） */
    CourseDB *db = coursedb_create_hash(1024);

    /* 启动时尝试加载默认数据文件 */
    printf("尝试加载默认数据文件 data.csv ...\n");
    load_from_csv("data.csv", db);              /* 加载已有数据（如果存在） */

    int running = 1;                            /* 主循环标志 */
    while (running) {
        show_menu();                            /* 显示菜单 */
        int ch = read_int("请选择: ", 0, 16);   /* 读取用户选择 */

        switch (ch) {
            case 0:  /* 退出程序 */
                if (read_int("退出前保存数据？(1=是/0=否): ", 0, 1)) {
                    save_to_csv("data.csv", db);          /* 用户选择保存 */
                }
                running = 0;                             /* 退出循环 */
                break;
            case 1:  do_insert(db); break;               /* 插入记录 */
            case 2:  do_delete(db); break;               /* 删除记录 */
            case 3:  do_update(db); break;               /* 修改成绩 */
            case 4:  do_find_by_id(db); break;           /* 精确查找 */
            case 5:  do_find_by_name(db); break;         /* 按姓名查找 */
            case 6:  do_find_by_course(db); break;       /* 按课程查找 */
            case 7:  do_filter(db); break;               /* 多条件筛选 */
            case 8:  do_sort(db); break;                 /* 多关键字排序 */
            case 9:  do_statistics(db); break;           /* 统计分析 */
            case 10: do_batch_delete(db); break;         /* 批量删除过期 */
            case 11: {                                   /* 显示全部记录 */
                CourseRecord **all = NULL; int n = 0;
                db->traverse(db->db, &all, &n);          /* 遍历获取全部 */
                print_records(all, n);
                free(all);
                break;
            }
            case 12: {                                   /* 生成随机测试数据 */
                int cnt = read_int("生成记录数量: ", 1, 100000);
                int gc = 0;
                CourseRecord *recs = generate_records(cnt, &gc);  /* 生成随机数据 */
                for (int i = 0; i < gc; i++) db->insert(db->db, &recs[i]);  /* 批量插入 */
                printf("[OK] 已生成并插入 %d 条记录，当前共 %d 条。\n", gc, db->get_size(db->db));
                free(recs);
                break;
            }
            case 13: {                                   /* 从 CSV 文件加载 */
                char fname[128];
                read_str("CSV文件名: ", fname, 128);
                load_from_csv(fname, db);                /* 加载数据 */
                break;
            }
            case 14:                                     /* 保存到 CSV */
                save_to_csv("data.csv", db);
                break;
            case 15: {                                   /* 性能对比测试 */
                int scale = read_int("选择测试规模: 1=100  2=1000  3=10000: ", 1, 3);
                int sizes[] = {100, 1000, 10000};        /* 三档规模 */
                run_performance_test(sizes[scale-1]);
                break;
            }
            case 16:                                     /* 功能测试 */
                run_functional_tests();
                break;
        }
    }

    /* 退出前自动保存数据 */
    save_to_csv("data.csv", db);
    db->destroy(db->db);                   /* 销毁底层数据结构 */
    free(db);                              /* 释放 CourseDB 结构体 */
    printf("再见！\n");                    /* 告别信息 */
    return 0;                              /* 正常退出 */
}
