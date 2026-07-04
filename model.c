/* model.c — 数据模型实现
 * 包含随机数据生成和格式化打印功能 */

#include "model.h"
#include <stdio.h>      /* printf, snprintf */
#include <stdlib.h>     /* malloc, free, srand, rand */
#include <string.h>     /* strcpy, strncpy, strlen */

/* ---- 姓名池：30个常见姓氏 ---- */
static const char *last_names[] = {
    "张","李","王","刘","陈","杨","赵","黄","周","吴",
    "徐","孙","胡","朱","高","林","郭","马","罗","郑",
    "梁","宋","谢","唐","韩","冯","于","董","萧","曹"
};
static const int LN_COUNT = 30;   /* 姓氏总数 */

/* ---- 姓名池：30个常见名字用字 ---- */
static const char *first_names[] = {
    "伟","芳","娜","敏","静","丽","强","磊","洋","勇",
    "军","杰","娟","涛","明","超","秀","霞","平","刚",
    "华","飞","斌","宇","浩","然","博","文","涵","睿"
};
static const int FN_COUNT = 30;   /* 名字用字总数 */

/* ---- 学院名称列表 ---- */
static const char *colleges[] = {
    "计算机科学与工程学院",
    "电子信息与电气工程学院",
    "数学与统计学院",
    "物理与光电工程学院",
    "经济管理学院",
    "外国语学院",
    "土木工程学院"
};
static const int COL_COUNT = 7;   /* 学院总数 */

/* ---- 课程列表：{课程编号, 课程名称} ---- */
static const char *courses[][2] = {
    {"CS300101", "数据结构与算法"},
    {"CS300102", "操作系统原理"},
    {"CS300103", "计算机网络"},
    {"CS300201", "数据库系统概论"},
    {"CS300202", "软件工程导论"},
    {"CS300203", "编译原理"},
    {"CS300301", "人工智能基础"},
    {"MA400101", "高等数学"},
    {"MA400102", "线性代数"},
    {"MA400201", "概率论与数理统计"},
    {"EN500101", "大学英语"},
    {"EE600101", "电路分析基础"},
};
static const int COURSE_COUNT = 12;  /* 课程总数 */

/* 打印单条记录：固定列宽格式化输出，各字段对齐 */
void print_record(const CourseRecord *r) {
    if (!r) { printf("(null record)\n"); return; }       /* 空指针防护 */
    printf("%-14s %-6s %-22s %-10s %-22s %4.1f %-8s %-11s %3d\n",
           r->student_id,    /* 学号，左对齐14列 */
           r->name,          /* 姓名，左对齐6列 */
           r->college,       /* 学院，左对齐22列 */
           r->course_id,     /* 课程编号，左对齐10列 */
           r->course_name,   /* 课程名称，左对齐22列 */
           r->credit,        /* 学分，4位列宽+1位小数 */
           r->semester,      /* 学期，左对齐8列 */
           r->enroll_date,   /* 选课日期，左对齐11列 */
           r->score);        /* 成绩，右对齐3列 */
}

/* 生成复合主键：将学号和课程编号用下划线连接
 * 格式如 "202401011234_CS300101" */
void make_key(const char *sid, const char *cid, char *key_buf, int buf_size) {
    if (!sid || !cid || !key_buf || buf_size <= 0) {     /* 参数校验 */
        if (key_buf && buf_size > 0) key_buf[0] = '\0';
        return;
    }
    snprintf(key_buf, buf_size, "%s_%s", sid, cid);
}

/* Fisher-Yates 洗牌算法：将数组元素随机打乱 */
static void shuffle(int *arr, int n) {
    for (int i = n - 1; i > 0; i--) {        /* 从最后一个元素向前遍历 */
        int j = rand() % (i + 1);             /* 在 [0, i] 范围内随机选一个位置 */
        int t = arr[i]; arr[i] = arr[j]; arr[j] = t;  /* 交换 arr[i] 和 arr[j] */
    }
}

/* 生成指定数量的随机选课记录
 * 使用预定义的姓名池、学院、课程列表随机组合 */
CourseRecord* generate_records(int count, int *out_count) {
    if (out_count) *out_count = 0;                          /* 初始化输出 */
    if (count <= 0) return NULL;                           /* 无效数量，返回空 */

    /* 分配四个索引数组，用于随机选取姓氏、名字、学院、课程 */
    int *ln_idx  = malloc(count * sizeof(int));   /* 姓氏索引数组 */
    int *fn_idx  = malloc(count * sizeof(int));   /* 名字用字索引数组 */
    int *col_idx = malloc(count * sizeof(int));   /* 学院索引数组 */
    int *crs_idx = malloc(count * sizeof(int));   /* 课程索引数组 */
    /* 任一分配失败即清理并返回 NULL */
    if (!ln_idx || !fn_idx || !col_idx || !crs_idx) {
        free(ln_idx); free(fn_idx); free(col_idx); free(crs_idx);
        return NULL;
    }

    /* 先用循环取模均匀填充，确保每种都被用到 */
    for (int i = 0; i < count; i++) {
        ln_idx[i]  = i % LN_COUNT;       /* 循环使用姓氏 */
        fn_idx[i]  = i % FN_COUNT;       /* 循环使用名字用字 */
        col_idx[i] = i % COL_COUNT;      /* 循环使用学院 */
        crs_idx[i] = i % COURSE_COUNT;   /* 循环使用课程 */
    }
    shuffle(ln_idx, count);   /* 将姓氏索引随机打乱 */
    shuffle(fn_idx, count);   /* 将名字索引随机打乱 */
    /* 学院和课程不做完全洗牌，只做随机偏移以增加变化 */
    for (int i = 0; i < count; i++) {
        col_idx[i] = (col_idx[i] + rand() % COL_COUNT) % COL_COUNT;        /* 随机偏移 */
        crs_idx[i] = (crs_idx[i] + rand() % COURSE_COUNT) % COURSE_COUNT;  /* 随机偏移 */
    }

    /* 分配记录数组 */
    CourseRecord *records = malloc(count * sizeof(CourseRecord));
    if (!records) {                                       /* 分配失败，清理并返回 */
        free(ln_idx); free(fn_idx); free(col_idx); free(crs_idx);
        return NULL;
    }
    for (int i = 0; i < count; i++) {
        CourseRecord *r = &records[i];  /* 指向当前要填充的记录 */

        /* 生成学号：年份(2020-2024) + 学院码(2位) + 班号(2位) + 序号(4位) */
        int year   = 2020 + rand() % 5;                /* 入学年份 2020~2024 */
        int col_no = col_idx[i] + 1;                   /* 学院编号 1~7 */
        int seq_no = i % 10000;                        /* 序号 0~9999，固定4位避免溢出 */
        {
            char tmp[32];
            int len = snprintf(tmp, sizeof(tmp), "%04d%02d%02d%04d",
                     year, col_no, rand() % 5 + 1, seq_no);  /* 拼成12位学号 */
            if (len > 12) len = 12;                    /* 防御性截断 */
            memcpy(r->student_id, tmp, (size_t)len);
            r->student_id[len] = '\0';
        }

        /* 生成姓名：随机姓氏 + 随机名字用字 */
        snprintf(r->name, 32, "%s%s",
                 last_names[ln_idx[i]], first_names[fn_idx[i]]);

        /* 赋值学院名称 */
        strncpy(r->college, colleges[col_idx[i]], 63);  /* 安全拷贝，最多63字符 */
        r->college[63] = '\0';                           /* 确保字符串结尾 */

        /* 赋值课程编号 */
        strncpy(r->course_id, courses[crs_idx[i]][0], 8);
        r->course_id[8] = '\0';

        /* 赋值课程名称 */
        strncpy(r->course_name, courses[crs_idx[i]][1], 63);
        r->course_name[63] = '\0';

        /* 随机生成学分：1.0 ~ 6.0，步长 0.5 */
        r->credit = (float)((rand() % 11) + 2) / 2.0f;

        /* 生成学期：年份 + 学期号，格式 YYYY-0N */
        int sem_year  = 2020 + rand() % 6;   /* 学期年份 2020~2025 */
        int sem_term  = (rand() % 2) + 1;    /* 学期号：1=春季，2=秋季 */
        {
            char tmp[16];
            int len = snprintf(tmp, sizeof(tmp), "%04d-0%d", sem_year, sem_term);
            if (len > 7) len = 7;
            memcpy(r->semester, tmp, (size_t)len);
            r->semester[len] = '\0';
        }

        /* 生成选课日期：春季学期在 2-4 月，秋季在 9-11 月 */
        int month = (sem_term == 1) ? (rand() % 3 + 2) : (rand() % 3 + 9);
        int day   = rand() % 28 + 1;         /* 日期 1~28 */
        {
            char tmp[16];
            int len = snprintf(tmp, sizeof(tmp), "%04d-%02d-%02d", sem_year, month, day);
            if (len > 10) len = 10;
            memcpy(r->enroll_date, tmp, (size_t)len);
            r->enroll_date[len] = '\0';
        }

        /* 随机生成成绩：0~100 */
        r->score = rand() % 101;
    }

    /* 释放临时索引数组 */
    free(ln_idx); free(fn_idx); free(col_idx); free(crs_idx);
    if (out_count) *out_count = count;   /* 输出实际生成数量 */
    return records;       /* 返回记录数组指针 */
}
