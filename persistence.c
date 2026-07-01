/* persistence.c — 数据持久化实现（CSV 读写）
 * 支持从 CSV 文件导入选课记录
 * 支持将内存中的记录导出为 CSV 文件
 * CSV 格式: 学号,姓名,学院,课程编号,课程名称,学分,学期,选课日期,成绩 */

#include "persistence.h"
#include <stdio.h>      /* fopen, fgets, fprintf, fclose, printf */
#include <stdlib.h>     /* free */
#include <string.h>     /* strncpy, strlen, memset, strtok_r, atof, atoi */

/* 从 CSV 文件加载记录到 CourseDB
 * 逐行解析 CSV，使用 strtok_r 按逗号分割字段
 * 自动跳过表头行（如果第一行不以数字开头） */
int load_from_csv(const char *filename, CourseDB *db) {
    FILE *fp = fopen(filename, "r");                  /* 以只读方式打开文件 */
    if (!fp) { printf("[错误] 无法打开文件: %s\n", filename); return -1; }  /* 打开失败 */
    int count = 0;                                     /* 加载计数 */
    char line[512];                                    /* 行缓冲区（足够容纳一条 CSV 行） */

    /* 检查第一行是否为表头 */
    if (fgets(line, sizeof(line), fp)) {               /* 读取第一行 */
        /* 如果第一个字符不是数字，则当作表头跳过 */
        if (line[0] < '0' || line[0] > '9')
            ; /* 是表头，跳过不做任何处理 */
        else
            goto parse; /* 不是表头，直接作为数据解析 */
    }
    { /* 作用域块：使 goto parse: 合法（跳过变量声明） */
        CourseRecord r;                                /* 临时的记录变量 */
    while (fgets(line, sizeof(line), fp)) {            /* 逐行读取 */
parse:
        memset(&r, 0, sizeof(r));                      /* 将记录清零 */
        char *token;                                   /* 当前字段指针 */
        char *saveptr;                                 /* strtok_r 的内部状态指针 */

        /* 用逗号和换行符作为分隔符，逐字段解析 */
        token = strtok_r(line, ",\n", &saveptr);       /* 解析第1个字段：学号 */
        if (!token) continue;                          /* 空行则跳过 */
        strncpy(r.student_id, token, 12); r.student_id[12] = '\0';  /* 拷贝学号，确保截断 */

        token = strtok_r(NULL, ",\n", &saveptr);       /* 解析第2个字段：姓名 */
        if (!token) continue;
        strncpy(r.name, token, 31); r.name[31] = '\0'; /* 拷贝姓名 */

        token = strtok_r(NULL, ",\n", &saveptr);       /* 解析第3个字段：学院 */
        if (!token) continue;
        strncpy(r.college, token, 63); r.college[63] = '\0';  /* 拷贝学院 */

        token = strtok_r(NULL, ",\n", &saveptr);       /* 解析第4个字段：课程编号 */
        if (!token) continue;
        strncpy(r.course_id, token, 8); r.course_id[8] = '\0';  /* 拷贝课程编号 */

        token = strtok_r(NULL, ",\n", &saveptr);       /* 解析第5个字段：课程名称 */
        if (!token) continue;
        strncpy(r.course_name, token, 63); r.course_name[63] = '\0';  /* 拷贝课程名称 */

        token = strtok_r(NULL, ",\n", &saveptr);       /* 解析第6个字段：学分 */
        if (!token) continue;
        r.credit = atof(token);                        /* 字符串转浮点数 */

        token = strtok_r(NULL, ",\n", &saveptr);       /* 解析第7个字段：学期 */
        if (!token) continue;
        strncpy(r.semester, token, 7); r.semester[7] = '\0';  /* 拷贝学期 */

        token = strtok_r(NULL, ",\n", &saveptr);       /* 解析第8个字段：选课日期 */
        if (!token) continue;
        strncpy(r.enroll_date, token, 10); r.enroll_date[10] = '\0';  /* 拷贝日期 */

        token = strtok_r(NULL, ",\n", &saveptr);       /* 解析第9个字段：成绩 */
        if (!token) continue;
        r.score = atoi(token);                         /* 字符串转整数 */

        /* 数据有效性校验：成绩 0~100 且学号非空 */
        if (r.score >= 0 && r.score <= 100 && r.student_id[0]) {
            db->insert(db->db, &r);                    /* 插入到数据库 */
            count++;
        }
    }
    } /* end scope block */
    fclose(fp);                                        /* 关闭文件 */
    printf("[OK] 从 %s 加载了 %d 条记录\n", filename, count);
    return count;                                      /* 返回成功加载数量 */
}

/* 将 CourseDB 中的全部记录保存为 CSV 文件 */
int save_to_csv(const char *filename, CourseDB *db) {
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
