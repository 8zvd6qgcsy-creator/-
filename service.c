/* service.c — 业务逻辑层实现
 * 包含多条件筛选、多关键字排序、五项统计分析和批量删除功能 */

#include "service.h"
#include <stdio.h>      /* printf */
#include <stdlib.h>     /* malloc, free, realloc, qsort */
#include <string.h>     /* strcmp, strstr, strcpy, strchr, memcpy, strncpy */

/* ---- 多条件筛选 ---- */

static int match_condition(const CourseRecord *r, const FilterCondition *fc) {
    if (fc->course_name[0]) {
        int hit = fc->course_fuzzy
                  ? (strstr(r->course_name, fc->course_name) != NULL)
                  : (strcmp(r->course_name, fc->course_name) == 0);
        if (!hit) return 0;
    }
    if (fc->semester[0]) {
        if (strcmp(r->semester, fc->semester) != 0) return 0;
    }
    if (fc->score_min >= 0) {
        if (r->score < fc->score_min || r->score > fc->score_max) return 0;
    }
    if (fc->college[0]) {
        if (strcmp(r->college, fc->college) != 0) return 0;
    }
    return 1;
}

/* 多条件筛选：遍历全部记录，按需扩容返回满足条件的记录指针数组 */
CourseRecord** filter_records(CourseDB *db, FilterCondition *fc, int *out_count) {
    *out_count = 0;
    CourseRecord **all = NULL;
    int total = 0;
    db->traverse(db->db, &all, &total);
    if (total == 0 || !all) {
        free(all);
        return NULL;
    }

    int cap = 16;
    CourseRecord **result = malloc(cap * sizeof(CourseRecord*));
    if (!result) {
        free(all);
        return NULL;
    }
    for (int i = 0; i < total; i++) {
        if (match_condition(all[i], fc)) {
            if (*out_count >= cap) {
                int next_cap = cap * 2;
                CourseRecord **tmp = realloc(result, next_cap * sizeof(CourseRecord*));
                if (!tmp) break;
                result = tmp;
                cap = next_cap;
            }
            result[(*out_count)++] = all[i];
        }
    }
    free(all);
    return result;
}

/* ---- 多关键字排序 ---- */

static SortKey *g_keys = NULL;
static int g_key_count = 0;

static int field_cmp(const CourseRecord *a, const CourseRecord *b, int field) {
    switch (field) {
        case 0: return (a->score > b->score) - (a->score < b->score);
        case 1: return strcmp(a->student_id, b->student_id);
        case 2: return (a->credit > b->credit) - (a->credit < b->credit);
        case 3: return strcmp(a->enroll_date, b->enroll_date);
        default: return 0;
    }
}

static int multi_cmp(const void *a, const void *b) {
    const CourseRecord *ra = *(const CourseRecord**)a;
    const CourseRecord *rb = *(const CourseRecord**)b;
    for (int i = 0; i < g_key_count; i++) {
        const SortKey *sk = &g_keys[i];
        int diff = field_cmp(ra, rb, sk->field);
        if (diff != 0) return sk->desc ? -diff : diff;
    }
    return 0;
}

/* 多关键字排序：按 priority 升序重排关键字后调用 qsort */
void sort_records(CourseRecord **arr, int count, SortKey *keys, int key_count) {
    if (!arr || count <= 1 || !keys || key_count <= 0) return;

    SortKey ordered[8];
    int nkeys = key_count > 8 ? 8 : key_count;
    for (int i = 0; i < nkeys; i++) ordered[i] = keys[i];
    for (int i = 1; i < nkeys; i++) {
        SortKey cur = ordered[i];
        int j = i - 1;
        while (j >= 0 && ordered[j].priority > cur.priority) {
            ordered[j + 1] = ordered[j];
            j--;
        }
        ordered[j + 1] = cur;
    }

    g_keys = ordered;
    g_key_count = nkeys;
    qsort(arr, (size_t)count, sizeof(CourseRecord*), multi_cmp);
    g_keys = NULL;
    g_key_count = 0;
}

/* ---- 统计分组比较器：O(N log N) 排序后单遍线性归并统计 ---- */

static int cmp_by_course_id(const void *a, const void *b) {
    const CourseRecord *ra = *(const CourseRecord**)a;
    const CourseRecord *rb = *(const CourseRecord**)b;
    return strcmp(ra->course_id, rb->course_id);
}

static int cmp_by_student_id(const void *a, const void *b) {
    const CourseRecord *ra = *(const CourseRecord**)a;
    const CourseRecord *rb = *(const CourseRecord**)b;
    return strcmp(ra->student_id, rb->student_id);
}

static int cmp_by_college(const void *a, const void *b) {
    const CourseRecord *ra = *(const CourseRecord**)a;
    const CourseRecord *rb = *(const CourseRecord**)b;
    return strcmp(ra->college, rb->college);
}

static int cmp_by_semester_course(const void *a, const void *b) {
    const CourseRecord *ra = *(const CourseRecord**)a;
    const CourseRecord *rb = *(const CourseRecord**)b;
    int c = strcmp(ra->semester, rb->semester);
    return c != 0 ? c : strcmp(ra->course_id, rb->course_id);
}

/* ---- 统计 4.1：每门课程选课人数 ---- */
void stat_course_enrollment(CourseDB *db) {
    CourseRecord **all = NULL;
    int n = 0;
    db->traverse(db->db, &all, &n);
    if (n == 0 || !all) { free(all); printf("无数据\n"); return; }

    qsort(all, (size_t)n, sizeof(CourseRecord*), cmp_by_course_id);

    printf("\n--- 4.1 每门课程选课人数 ---\n");
    printf("%-12s %-24s %8s\n", "课程编号", "课程名称", "选课人数");
    printf("----------------------------------------------\n");
    int sc = 0;
    int i = 0;
    while (i < n) {
        int j = i + 1;
        while (j < n && strcmp(all[j]->course_id, all[i]->course_id) == 0) j++;
        printf("%-12s %-24s %8d\n", all[i]->course_id, all[i]->course_name, j - i);
        sc++;
        i = j;
    }
    printf("共 %d 门课程\n", sc);
    free(all);
}

/* ---- 统计 4.2：每位学生选课门数与总学分 ---- */
void stat_student_courses(CourseDB *db) {
    CourseRecord **all = NULL;
    int n = 0;
    db->traverse(db->db, &all, &n);
    if (n == 0 || !all) { free(all); printf("无数据\n"); return; }

    qsort(all, (size_t)n, sizeof(CourseRecord*), cmp_by_student_id);

    printf("\n--- 4.2 每位学生选课门数与总学分 ---\n");
    printf("%-14s %-8s %6s %8s\n", "学号", "姓名", "门数", "总学分");
    printf("------------------------------------------\n");
    int sc = 0;
    int i = 0;
    while (i < n) {
        int j = i;
        float total_credit = 0.0f;
        while (j < n && strcmp(all[j]->student_id, all[i]->student_id) == 0) {
            total_credit += all[j]->credit;
            j++;
        }
        printf("%-14s %-8s %6d %8.1f\n", all[i]->student_id, all[i]->name,
               j - i, total_credit);
        sc++;
        i = j;
    }
    printf("共 %d 位学生\n", sc);
    free(all);
}

/* ---- 统计 4.3：各学院选课人数分布 ---- */
void stat_college_distribution(CourseDB *db) {
    CourseRecord **all = NULL;
    int n = 0;
    db->traverse(db->db, &all, &n);
    if (n == 0 || !all) { free(all); printf("无数据\n"); return; }

    qsort(all, (size_t)n, sizeof(CourseRecord*), cmp_by_college);

    printf("\n--- 4.3 各学院选课人数分布 ---\n");
    printf("%-32s %8s %8s\n", "学院", "选课人次", "占比");
    printf("---------------------------------------------------\n");
    int i = 0;
    while (i < n) {
        int j = i + 1;
        while (j < n && strcmp(all[j]->college, all[i]->college) == 0) j++;
        int cnt = j - i;
        printf("%-32s %8d %7.1f%%\n", all[i]->college, cnt, 100.0 * cnt / n);
        i = j;
    }
    free(all);
}

/* ---- 统计 4.4：按学期统计 ---- */
void stat_semester_distribution(CourseDB *db) {
    CourseRecord **all = NULL;
    int n = 0;
    db->traverse(db->db, &all, &n);
    if (n == 0 || !all) { free(all); printf("无数据\n"); return; }

    qsort(all, (size_t)n, sizeof(CourseRecord*), cmp_by_semester_course);

    printf("\n--- 4.4 按学期统计 ---\n");
    printf("%-8s %8s %8s\n", "学期", "选课人次", "课程数");
    printf("--------------------------------\n");
    int i = 0;
    while (i < n) {
        int j = i;
        int courses = 0;
        const char *prev_cid = NULL;
        while (j < n && strcmp(all[j]->semester, all[i]->semester) == 0) {
            if (!prev_cid || strcmp(all[j]->course_id, prev_cid) != 0) {
                courses++;
                prev_cid = all[j]->course_id;
            }
            j++;
        }
        printf("%-8s %8d %8d\n", all[i]->semester, j - i, courses);
        i = j;
    }
    free(all);
}

/* ---- 统计 4.5：成绩分布统计 ---- */
void stat_score_distribution(CourseDB *db) {
    CourseRecord **all = NULL;
    int n = 0;
    db->traverse(db->db, &all, &n);
    if (n == 0 || !all) { free(all); printf("无数据\n"); return; }

    int bins[5] = {0};
    for (int i = 0; i < n; i++) {
        int s = all[i]->score;
        if (s >= 90)      bins[0]++;
        else if (s >= 80) bins[1]++;
        else if (s >= 70) bins[2]++;
        else if (s >= 60) bins[3]++;
        else              bins[4]++;
    }
    printf("\n--- 4.5 成绩分布统计 ---\n");
    printf("%-12s %8s %8s\n", "分数段", "人数", "占比");
    printf("-----------------------------------\n");
    const char *labels[] = {"优秀(90-100)","良好(80-89)","中等(70-79)","及格(60-69)","不及格(0-59)"};
    for (int i = 0; i < 5; i++)
        printf("%-12s %8d %7.1f%%\n", labels[i], bins[i], 100.0 * bins[i] / n);
    free(all);
}

/* ---- 批量删除过期记录（纯业务逻辑） ---- */
int batch_delete_expired(CourseDB *db, const char *cutoff_date) {
    CourseRecord **all = NULL;
    int n = 0;
    db->traverse(db->db, &all, &n);
    if (n == 0 || !all) { free(all); return 0; }

    char (*to_delete)[22] = malloc((size_t)n * 22);
    if (!to_delete) { free(all); return 0; }
    int del_cnt = 0;
    for (int i = 0; i < n; i++) {
        if (strcmp(all[i]->enroll_date, cutoff_date) < 0) {
            make_key(all[i]->student_id, all[i]->course_id, to_delete[del_cnt], 22);
            del_cnt++;
        }
    }
    free(all);

    if (del_cnt == 0) { free(to_delete); return 0; }

    int deleted = 0;
    for (int i = 0; i < del_cnt; i++) {
        char sid[13], cid[9];
        char *p = strchr(to_delete[i], '_');
        if (!p) continue;
        size_t s_len = (size_t)(p - to_delete[i]);
        if (s_len > 12) s_len = 12;
        memcpy(sid, to_delete[i], s_len);
        sid[s_len] = '\0';
        strncpy(cid, p + 1, 8);
        cid[8] = '\0';
        if (db->delete(db->db, sid, cid)) deleted++;
    }
    free(to_delete);
    return deleted;
}
