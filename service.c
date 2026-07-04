/* service.c — 业务逻辑层实现
 * 包含多条件筛选、多关键字排序、五项统计分析和批量删除功能 */

#include "service.h"
#include <stdio.h>      /* printf, getchar, scanf */
#include <stdlib.h>     /* malloc, free, realloc */
#include <string.h>     /* strcmp, strstr, strcpy, strchr, memcpy, strncpy */
#include <unistd.h>     /* isatty */

/* ---- 多条件筛选 ---- */

/* 判断一条记录是否匹配给定的筛选条件
 * 所有非空条件均需满足（AND 逻辑）
 * 返回 1 表示匹配，0 表示不匹配 */
static int match_condition(const CourseRecord *r, const FilterCondition *fc) {
    /* 条件1：课程名称匹配 */
    if (fc->course_name[0]) {                            /* 若课程名称条件非空 */
        int hit = fc->course_fuzzy                       /* 根据模糊标志选匹配方式 */
                  ? (strstr(r->course_name, fc->course_name) != NULL)  /* 模糊：子串匹配 */
                  : (strcmp(r->course_name, fc->course_name) == 0);   /* 精确：完全相等 */
        if (!hit) return 0;                              /* 不满足则直接排除 */
    }
    /* 条件2：学期匹配 */
    if (fc->semester[0]) {                               /* 若学期条件非空 */
        if (strcmp(r->semester, fc->semester) != 0) return 0;  /* 精确匹配学期 */
    }
    /* 条件3：成绩区间 */
    if (fc->score_min >= 0) {                            /* -1 表示不筛选 */
        if (r->score < fc->score_min || r->score > fc->score_max) return 0;  /* 不在区间内则排除 */
    }
    /* 条件4：学院匹配 */
    if (fc->college[0]) {                                /* 若学院条件非空 */
        if (strcmp(r->college, fc->college) != 0) return 0;  /* 精确匹配学院 */
    }
    return 1;                                            /* 所有条件都满足 */
}

/* 多条件筛选：遍历全部记录，返回满足条件的记录指针数组 */
CourseRecord** filter_records(CourseDB *db, FilterCondition *fc, int *out_count) {
    if (out_count) *out_count = 0;
    if (!db || !fc || !out_count) return NULL;           /* 参数校验 */
    CourseRecord **all = NULL;
    int total = 0;
    db->traverse(db->db, &all, &total);                  /* 获取数据库全部记录 */
    if (total <= 0) { free(all); return NULL; }
    CourseRecord **result = malloc(total * sizeof(CourseRecord*));  /* 最坏情况全部匹配 */
    if (!result) { free(all); return NULL; }             /* 分配失败 */
    for (int i = 0; i < total; i++) {
        if (match_condition(all[i], fc))                 /* 逐条判断是否满足条件 */
            result[(*out_count)++] = all[i];             /* 满足则加入结果 */
    }
    free(all);                                           /* 释放临时数组 */
    return result;
}

/* ---- 多关键字排序 ---- */

/* 全局变量：用全局变量传递排序参数给 qsort 的比较函数
 * 因为 qsort 的比较函数签名固定，无法直接传额外参数 */
static SortKey *g_keys = NULL;     /* 排序关键字数组 */
static int g_key_count = 0;        /* 关键字数量 */

/* 单字段比较：根据 field 编号比较两条记录的对应字段
 * 返回值: 负数(a<b), 零(相等), 正数(a>b) */
static int field_cmp(const CourseRecord *a, const CourseRecord *b, int field) {
    switch (field) {
        case 0: /* 按成绩比较 */
            return a->score - b->score;
        case 1: /* 按学号字典序比较 */
            return strcmp(a->student_id, b->student_id);
        case 2: /* 按学分比较（浮点转符号） */
            return (a->credit > b->credit) - (a->credit < b->credit);
        case 3: /* 按选课日期字典序比较 */
            return strcmp(a->enroll_date, b->enroll_date);
        default:
            return 0;
    }
}

/* 多关键字比较函数：符合 qsort 的签名 int (*)(const void*, const void*)
 * 按优先级依次比较各关键字，第一个产生差异的字段决定顺序 */
static int multi_cmp(const void *a, const void *b) {
    const CourseRecord *ra = *(const CourseRecord**)a;  /* 解引用指针得到记录指针 */
    const CourseRecord *rb = *(const CourseRecord**)b;
    for (int i = 0; i < g_key_count; i++) {              /* 按优先级遍历关键字 */
        SortKey *sk = &g_keys[i];
        int diff = field_cmp(ra, rb, sk->field);          /* 比较当前字段 */
        if (diff != 0) return sk->desc ? -diff : diff;    /* 有差异：降序取反，升序直接返回 */
    }
    return 0;                                              /* 全部字段相等 */
}

/* 多关键字排序：设置全局参数后调用 qsort */
void sort_records(CourseRecord **arr, int count, SortKey *keys, int key_count) {
    g_keys = keys;                                         /* 设置全局排序关键字 */
    g_key_count = key_count;                               /* 设置关键字数量 */
    qsort(arr, count, sizeof(CourseRecord*), multi_cmp);  /* C 标准库快速排序 */
}

/* ---- 统计 4.1：每门课程选课人数 ---- */
void stat_course_enrollment(CourseDB *db) {
    if (!db) { printf("无数据\n"); return; }
    CourseRecord **all = NULL;
    int n = 0;
    db->traverse(db->db, &all, &n);          /* 获取全部记录 */
    if (n == 0) { printf("无数据\n"); free(all); return; }

    /* 用简单结构收集统计信息 */
    typedef struct { char id[16]; char name[64]; int cnt; } Stat;  /* 统计项：课程编号、名称、人数 */
    Stat *stats = NULL;
    int sc = 0, cap = 16;                    /* sc=当前统计项数, cap=数组容量 */
    stats = malloc(cap * sizeof(Stat));
    if (!stats) { printf("[错误] 内存不足\n"); free(all); return; }

    /* 遍历所有记录，按课程编号分组计数 */
    for (int i = 0; i < n; i++) {
        char *cid = all[i]->course_id;       /* 当前记录课程编号 */
        int found = -1;
        for (int j = 0; j < sc; j++) {       /* 在已有统计中查找 */
            if (strcmp(stats[j].id, cid) == 0) { found = j; break; }
        }
        if (found >= 0) {
            stats[found].cnt++;              /* 已存在：计数加 1 */
        } else {
            if (sc >= cap) {                 /* 扩容 */
                cap *= 2;
                Stat *na = realloc(stats, cap * sizeof(Stat));
                if (!na) break;              /* 扩容失败：中止统计 */
                stats = na;
            }
            strcpy(stats[sc].id, cid);       /* 新课程：记录编号 */
            strcpy(stats[sc].name, all[i]->course_name);  /* 记录名称 */
            stats[sc].cnt = 1;               /* 初始计数 1 */
            sc++;
        }
    }
    /* 输出统计结果 */
    printf("\n--- 4.1 每门课程选课人数 ---\n");
    printf("%-12s %-24s %8s\n", "课程编号", "课程名称", "选课人数");
    printf("----------------------------------------------\n");
    for (int i = 0; i < sc; i++)
        printf("%-12s %-24s %8d\n", stats[i].id, stats[i].name, stats[i].cnt);
    printf("共 %d 门课程\n", sc);
    free(stats); free(all);
}

/* ---- 统计 4.2：每位学生选课门数与总学分 ---- */
void stat_student_courses(CourseDB *db) {
    if (!db) { printf("无数据\n"); return; }
    CourseRecord **all = NULL;
    int n = 0;
    db->traverse(db->db, &all, &n);
    if (n == 0) { printf("无数据\n"); free(all); return; }

    typedef struct { char sid[16]; char name[32]; int cnt; float total_credit; } Stu;
    Stu *stats = NULL;
    int sc = 0, cap = 16;
    stats = malloc(cap * sizeof(Stu));
    if (!stats) { printf("[错误] 内存不足\n"); free(all); return; }

    for (int i = 0; i < n; i++) {
        char *sid = all[i]->student_id;      /* 当前记录学号 */
        int found = -1;
        for (int j = 0; j < sc; j++) {
            if (strcmp(stats[j].sid, sid) == 0) { found = j; break; }
        }
        if (found >= 0) {
            stats[found].cnt++;              /* 已存在：门数 +1 */
            stats[found].total_credit += all[i]->credit;  /* 累加学分 */
        } else {
            if (sc >= cap) {
                cap *= 2;
                Stu *na = realloc(stats, cap * sizeof(Stu));
                if (!na) break;
                stats = na;
            }
            strcpy(stats[sc].sid, sid);
            strcpy(stats[sc].name, all[i]->name);
            stats[sc].cnt = 1;
            stats[sc].total_credit = all[i]->credit;
            sc++;
        }
    }
    printf("\n--- 4.2 每位学生选课门数与总学分 ---\n");
    printf("%-14s %-8s %6s %8s\n", "学号", "姓名", "门数", "总学分");
    printf("------------------------------------------\n");
    for (int i = 0; i < sc; i++)
        printf("%-14s %-8s %6d %8.1f\n", stats[i].sid, stats[i].name,
               stats[i].cnt, stats[i].total_credit);
    printf("共 %d 位学生\n", sc);
    free(stats); free(all);
}

/* ---- 统计 4.3：各学院选课人数分布 ---- */
void stat_college_distribution(CourseDB *db) {
    if (!db) { printf("无数据\n"); return; }
    CourseRecord **all = NULL;
    int n = 0;
    db->traverse(db->db, &all, &n);
    if (n == 0) { printf("无数据\n"); free(all); return; }

    typedef struct { char name[64]; int cnt; } Col;  /* 学院统计项 */
    Col *stats = NULL;
    int sc = 0, cap = 16;
    stats = malloc(cap * sizeof(Col));
    if (!stats) { printf("[错误] 内存不足\n"); free(all); return; }

    for (int i = 0; i < n; i++) {
        char *col = all[i]->college;         /* 当前记录学院 */
        int found = -1;
        for (int j = 0; j < sc; j++) {
            if (strcmp(stats[j].name, col) == 0) { found = j; break; }
        }
        if (found >= 0) stats[found].cnt++;  /* 已存在：计数 +1 */
        else {
            if (sc >= cap) {
                cap *= 2;
                Col *na = realloc(stats, cap * sizeof(Col));
                if (!na) break;
                stats = na;
            }
            strcpy(stats[sc].name, col);
            stats[sc].cnt = 1;
            sc++;
        }
    }
    printf("\n--- 4.3 各学院选课人数分布 ---\n");
    printf("%-32s %8s %8s\n", "学院", "选课人次", "占比");
    printf("---------------------------------------------------\n");
    for (int i = 0; i < sc; i++)
        printf("%-32s %8d %7.1f%%\n", stats[i].name, stats[i].cnt,
               100.0 * stats[i].cnt / n);    /* 计算百分比 */
    free(stats); free(all);
}

/* ---- 统计 4.4：按学期统计 ---- */
void stat_semester_distribution(CourseDB *db) {
    if (!db) { printf("无数据\n"); return; }
    CourseRecord **all = NULL;
    int n = 0;
    db->traverse(db->db, &all, &n);
    if (n == 0) { printf("无数据\n"); free(all); return; }

    typedef struct { char sem[8]; int cnt; int courses; } Sem;  /* 学期统计项：人次、课程数 */
    Sem *stats = NULL;
    int sc = 0, cap = 16;
    stats = malloc(cap * sizeof(Sem));
    if (!stats) { printf("[错误] 内存不足\n"); free(all); return; }

    /* 第一遍：按学期分组统计人次 */
    for (int i = 0; i < n; i++) {
        int found = -1;
        for (int j = 0; j < sc; j++) {
            if (strcmp(stats[j].sem, all[i]->semester) == 0) { found = j; break; }
        }
        if (found >= 0) {
            stats[found].cnt++;              /* 已存在：人次 +1 */
        } else {
            if (sc >= cap) {
                cap *= 2;
                Sem *na = realloc(stats, cap * sizeof(Sem));
                if (!na) break;
                stats = na;
            }
            strcpy(stats[sc].sem, all[i]->semester);
            stats[sc].cnt = 1;
            sc++;
        }
    }
    /* 第二遍：统计每学期不同课程数（去重计数） */
    for (int i = 0; i < sc; i++) {
        char **ids = malloc(stats[i].cnt * sizeof(char*));  /* 暂存出现的课程编号 */
        if (!ids) { stats[i].courses = 0; continue; }       /* 分配失败：课程数记 0 */
        int idn = 0;                                         /* 去重后的课程数 */
        for (int j = 0; j < n; j++) {
            if (strcmp(all[j]->semester, stats[i].sem) != 0) continue;  /* 跳过其他学期 */
            int dup = 0;                                     /* 查重标记 */
            for (int k = 0; k < idn; k++)
                if (strcmp(ids[k], all[j]->course_id) == 0) { dup = 1; break; }
            if (!dup) ids[idn++] = (char*)all[j]->course_id; /* 不重复则记录 */
        }
        stats[i].courses = idn;                              /* 保存去重课程数 */
        free(ids);
    }
    printf("\n--- 4.4 按学期统计 ---\n");
    printf("%-8s %8s %8s\n", "学期", "选课人次", "课程数");
    printf("--------------------------------\n");
    for (int i = 0; i < sc; i++)
        printf("%-8s %8d %8d\n", stats[i].sem, stats[i].cnt, stats[i].courses);
    free(stats); free(all);
}

/* ---- 统计 4.5：成绩分布统计 ---- */
void stat_score_distribution(CourseDB *db) {
    if (!db) { printf("无数据\n"); return; }
    CourseRecord **all = NULL;
    int n = 0;
    db->traverse(db->db, &all, &n);
    if (n == 0) { printf("无数据\n"); free(all); return; }

    /* 五个分数段：优秀(90-100), 良好(80-89), 中等(70-79), 及格(60-69), 不及格(0-59) */
    int bins[5] = {0};
    for (int i = 0; i < n; i++) {
        int s = all[i]->score;
        if (s >= 90)      bins[0]++;  /* 优秀 */
        else if (s >= 80) bins[1]++;  /* 良好 */
        else if (s >= 70) bins[2]++;  /* 中等 */
        else if (s >= 60) bins[3]++;  /* 及格 */
        else              bins[4]++;  /* 不及格 */
    }
    printf("\n--- 4.5 成绩分布统计 ---\n");
    printf("%-12s %8s %8s\n", "分数段", "人数", "占比");
    printf("-----------------------------------\n");
    const char *labels[] = {"优秀(90-100)","良好(80-89)","中等(70-79)","及格(60-69)","不及格(0-59)"};
    for (int i = 0; i < 5; i++)
        printf("%-12s %8d %7.1f%%\n", labels[i], bins[i], 100.0 * bins[i] / n);
    free(all);
}

/* ---- 批量删除过期记录 ---- */
int batch_delete_expired(CourseDB *db, const char *cutoff_date) {
    if (!db || !cutoff_date) { printf("[错误] 参数为空\n"); return 0; }  /* 参数校验 */
    CourseRecord **all = NULL;
    int n = 0;
    db->traverse(db->db, &all, &n);
    if (n <= 0) { free(all); printf("无过期记录。\n"); return 0; }

    /* 收集选课日期早于 cutoff_date 的记录键 */
    char (*to_delete)[22] = malloc((size_t)n * 22);      /* 最多 n 条待删除，每条键 22 字节 */
    if (!to_delete) { free(all); printf("[错误] 内存不足\n"); return 0; }
    int del_cnt = 0;                               /* 待删除计数 */
    for (int i = 0; i < n; i++) {
        if (strcmp(all[i]->enroll_date, cutoff_date) < 0) {   /* 日期早于截止日期（字典序比较） */
            make_key(all[i]->student_id, all[i]->course_id, to_delete[del_cnt], 22);  /* 生成键 */
            del_cnt++;
        }
    }
    free(all);

    if (del_cnt == 0) { free(to_delete); printf("无过期记录。\n"); return 0; }

    /* 确认删除：交互模式下提示用户，非交互模式（管道/重定向）自动确认 */
    if (isatty(STDIN_FILENO)) {
        printf("即将删除 %d 条选课日期早于 %s 的记录，确认？(y/n): ", del_cnt, cutoff_date);
        fflush(stdout);
        char ch = getchar();                      /* 读取用户确认 */
        while (getchar() != '\n');                /* 清空输入缓冲区 */
        if (ch != 'y' && ch != 'Y') { free(to_delete); printf("取消删除。\n"); return 0; }
    } else {
        /* 非交互模式：直接执行，不等待输入 */
        printf("即将删除 %d 条选课日期早于 %s 的记录（非交互模式，自动确认）。\n",
               del_cnt, cutoff_date);
    }

    /* 执行删除：从复合键中分离学号和课程编号 */
    for (int i = 0; i < del_cnt; i++) {
        char sid[13], cid[9];
        char *p = strchr(to_delete[i], '_');      /* 找到下划线分隔符位置 */
        if (!p) continue;                          /* 无效键跳过 */
        int s_len = p - to_delete[i];              /* 学号部分长度 = 下划线位置 - 键起始 */
        if (s_len > 12) s_len = 12;               /* 限制学号长度 */
        memcpy(sid, to_delete[i], s_len); sid[s_len] = '\0';  /* 拷贝学号并添加结束符 */
        strncpy(cid, p + 1, 8); cid[8] = '\0';    /* 拷贝课程编号 */
        db->delete(db->db, sid, cid);             /* 调用删除接口 */
    }
    printf("[OK] 已删除 %d 条过期记录。\n", del_cnt);
    free(to_delete);
    return del_cnt;
}
