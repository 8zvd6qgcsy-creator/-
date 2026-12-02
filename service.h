/* service.h — 业务逻辑层（筛选、排序、统计、批量删除）
 * 提供对选课记录的高级操作，包括多条件筛选、多关键字排序
 * 以及五项数据统计分析功能 */

#ifndef SERVICE_H
#define SERVICE_H

#include "model.h"
#include "course_db.h"

/* 筛选条件结构体：用于多条件组合查询 */
typedef struct {
    char course_name[64];     /* 课程名称筛选条件，空串表示不筛选 */
    int  course_fuzzy;        /* 课程名匹配模式：0=精确匹配，1=模糊匹配 */
    char semester[8];         /* 学期筛选条件，空串表示不筛选 */
    int  score_min;           /* 成绩下限，-1 表示不筛选 */
    int  score_max;           /* 成绩上限 */
    char college[64];         /* 学院筛选条件，空串表示不筛选 */
} FilterCondition;

/* 排序关键字结构体 */
typedef struct {
    int field;      /* 排序字段：0=成绩, 1=学号, 2=学分, 3=选课日期 */
    int desc;       /* 排序方向：1=降序, 0=升序 */
    int priority;   /* 优先级：0 最高（多关键字排序时使用） */
} SortKey;

/* 多条件筛选过滤记录
 * 返回匹配记录的指针数组（malloc 分配），调用者需 free */
CourseRecord** filter_records(CourseDB *db, FilterCondition *fc, int *out_count);

/* 多关键字排序（原地排序 CourseRecord* 数组）
 * 使用 C 标准库 qsort，支持最多 4 个排序字段 */
void sort_records(CourseRecord **arr, int count, SortKey *keys, int key_count);

/* ---- 五项统计功能 ---- */

/* 4.1 统计每门课程的选择人数 */
void stat_course_enrollment(CourseDB *db);

/* 4.2 统计每位学生的选课门数和总学分 */
void stat_student_courses(CourseDB *db);

/* 4.3 统计各学院的选课人次分布及占比 */
void stat_college_distribution(CourseDB *db);

/* 4.4 按学期统计选课人次和开课数量 */
void stat_semester_distribution(CourseDB *db);

/* 4.5 按分数段统计成绩分布（优秀/良好/中等/及格/不及格） */
void stat_score_distribution(CourseDB *db);

/* 批量删除选课日期早于 cutoff_date 的过期记录
 * 参数 cutoff_date: 截止日期，格式 "YYYY-MM-DD"
 * 返回实际删除的记录条数（纯业务逻辑，确认提示由调用方负责） */
int batch_delete_expired(CourseDB *db, const char *cutoff_date);

#endif  /* SERVICE_H */
