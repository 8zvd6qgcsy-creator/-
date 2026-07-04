/* persistence.c — 数据持久化实现（CSV 读写）
 * 支持从 CSV 文件导入选课记录
 * 支持将内存中的记录导出为 CSV 文件
 * CSV 格式: 学号,姓名,学院,课程编号,课程名称,学分,学期,选课日期,成绩 */

#define _POSIX_C_SOURCE 200809L   /* 启用 strtok_r 等 POSIX 函数声明，避免隐式声明导致的指针截断 */
#include "persistence.h"
#include <stdio.h>      /* fopen, fgets, fprintf, fclose, printf */
#include <stdlib.h>     /* free, atof, atoi */
#include <string.h>     /* strncpy, strlen, memset, strtok_r */

/* 解析一行 CSV 到 CourseRecord，成功返回 1，字段缺失返回 0 */
static int parse_csv_line(const char *line, CourseRecord *r) {
    memset(r, 0, sizeof(*r));                          /* 清零记录 */
    char buf[512];
    strncpy(buf, line, sizeof(buf) - 1);              /* 拷贝到可写缓冲 */
    buf[sizeof(buf) - 1] = '\0';

    char *saveptr = NULL;
    /* 用逗号和换行符作为分隔符，逐字段解析 */
    char *token = strtok_r(buf, ",\n", &saveptr);      /* 第1字段：学号 */
    if (!token) return 0;
    strncpy(r->student_id, token, 12); r->student_id[12] = '\0';

    token = strtok_r(NULL, ",\n", &saveptr);           /* 第2字段：姓名 */
    if (!token) return 0;
    strncpy(r->name, token, 31); r->name[31] = '\0';

    token = strtok_r(NULL, ",\n", &saveptr);           /* 第3字段：学院 */
    if (!token) return 0;
    strncpy(r->college, token, 63); r->college[63] = '\0';

    token = strtok_r(NULL, ",\n", &saveptr);           /* 第4字段：课程编号 */
    if (!token) return 0;
    strncpy(r->course_id, token, 8); r->course_id[8] = '\0';

    token = strtok_r(NULL, ",\n", &saveptr);           /* 第5字段：课程名称 */
    if (!token) return 0;
    strncpy(r->course_name, token, 63); r->course_name[63] = '\0';

    token = strtok_r(NULL, ",\n", &saveptr);           /* 第6字段：学分 */
    if (!token) return 0;
    r->credit = (float)atof(token);

    token = strtok_r(NULL, ",\n", &saveptr);           /* 第7字段：学期 */
    if (!token) return 0;
    strncpy(r->semester, token, 7); r->semester[7] = '\0';

    token = strtok_r(NULL, ",\n", &saveptr);           /* 第8字段：选课日期 */
    if (!token) return 0;
    strncpy(r->enroll_date, token, 10); r->enroll_date[10] = '\0';

    token = strtok_r(NULL, ",\n", &saveptr);           /* 第9字段：成绩 */
    if (!token) return 0;
    r->score = atoi(token);
    return 1;
}

/* 从 CSV 文件加载记录到 CourseDB
 * 逐行解析 CSV，自动跳过表头行（如果第一行不以数字开头） */
int load_from_csv(const char *filename, CourseDB *db) {
    if (!filename || !db) { printf("[错误] 参数为空\n"); return -1; }  /* 参数校验 */
    FILE *fp = fopen(filename, "r");                  /* 以只读方式打开文件 */
    if (!fp) { printf("[错误] 无法打开文件: %s\n", filename); return -1; }  /* 打开失败 */
    int count = 0;                                     /* 加载计数 */
    char line[512];                                    /* 行缓冲区（足够容纳一条 CSV 行） */
    int header_skipped = 0;                            /* 表头是否已跳过 */

    while (fgets(line, sizeof(line), fp)) {            /* 逐行读取 */
        /* 第一个非空行若不以数字开头，视为表头跳过 */
        if (!header_skipped) {
            header_skipped = 1;
            if (line[0] < '0' || line[0] > '9') continue;  /* 是表头，跳过 */
        }
        CourseRecord r;
        if (!parse_csv_line(line, &r)) continue;       /* 解析失败：跳过该行 */
        /* 数据有效性校验：成绩 0~100 且学号非空 */
        if (r.score >= 0 && r.score <= 100 && r.student_id[0]) {
            if (db->insert(db->db, &r)) count++;        /* 插入成功才计数 */
        }
    }
    fclose(fp);                                        /* 关闭文件 */
    printf("[OK] 从 %s 加载了 %d 条记录\n", filename, count);
    return count;                                      /* 返回成功加载数量 */
}

/* 将 CourseDB 中的全部记录保存为 CSV 文件 */
int save_to_csv(const char *filename, CourseDB *db) {
    if (!filename || !db) { printf("[错误] 参数为空\n"); return -1; }  /* 参数校验 */
    FILE *fp = fopen(filename, "w");                   /* 以写入方式打开文件 */
    if (!fp) { printf("[错误] 无法写入文件: %s\n", filename); return -1; }  /* 打开失败 */

    /* 写入 CSV 表头 */
    fprintf(fp, "学号,姓名,学院,课程编号,课程名称,学分,学期,选课日期,成绩\n");

    /* 遍历数据库获取所有记录 */
    CourseRecord **all = NULL;
    int count = 0;
    db->traverse(db->db, &all, &count);                /* 获取所有记录指针 */

    /* 逐条写入 CSV */
    for (int i = 0; i < count; i++) {
        CourseRecord *r = all[i];
        fprintf(fp, "%s,%s,%s,%s,%s,%.1f,%s,%s,%d\n",
                r->student_id,    /* 学号 */
                r->name,          /* 姓名 */
                r->college,       /* 学院 */
                r->course_id,     /* 课程编号 */
                r->course_name,   /* 课程名称 */
                r->credit,        /* 学分（保留1位小数） */
                r->semester,      /* 学期 */
                r->enroll_date,   /* 选课日期 */
                r->score);        /* 成绩 */
    }
    free(all);                                         /* 释放遍历结果数组 */
    fclose(fp);                                        /* 关闭文件 */
    printf("[OK] 已保存 %d 条记录到 %s\n", count, filename);
    return count;                                      /* 返回保存数量 */
}
