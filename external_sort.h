/* external_sort.h — 附加任务2：内存受限环境下的外部排序
 *
 * 模拟内存仅能容纳 MEMORY_LIMIT 条记录的极端场景，
 * 对 10万条选课记录按学号进行外部排序（K路归并排序）。
 * 排序过程中输出中间过程信息（每轮归并的读写次数、临时文件数量等），
 * 并分析 I/O 开销与时间复杂度。
 *
 * 开发环境: macOS / GCC / C99
 * 所有数据结构和排序算法均自主实现，不依赖任何第三方库。
 */

#ifndef EXTERNAL_SORT_H
#define EXTERNAL_SORT_H

#include "model.h"          /* CourseRecord 结构体定义 */
#include <stdio.h>          /* FILE, fprintf */
#include <time.h>           /* clock_t */

/* ── 核心参数 ─────────────────────────────────────────── */
#define MEMORY_LIMIT    1000    /* 内存最多容纳的记录数（模拟极端限制） */
#define TOTAL_RECORDS   100000  /* 待排序的总记录数 */
#define K_WAY           10      /* K路归并的路数 */

/* ── 排序过程统计信息 ────────────────────────────────── */
typedef struct {
    long long record_reads;         /* 累计读取记录数 */
    long long record_writes;        /* 累计写入记录数 */
    long long comparisons;          /* 累计比较次数（用于复杂度分析） */
    int       temp_files_created;   /* 创建的临时文件总数 */
    int       max_temp_files;       /* 某一时刻同时存在的最大临时文件数 */
    int       merge_passes;         /* 归并轮数（Pass数） */
    double    elapsed_seconds;      /* 总耗时（秒） */
    int       initial_runs;         /* 初段数量 */
    int       total_records;        /* 实际处理的记录总数 */
} SortStats;

/* ── K路归并的堆节点 ────────────────────────────────── */
typedef struct {
    CourseRecord record;            /* 当前记录 */
    int run_index;                  /* 来自哪个输入段（run） */
} HeapNode;

/* 小根堆结构 */
typedef struct {
    HeapNode *data;                 /* 堆数组，data[0] 不使用 */
    int size;                       /* 当前堆大小 */
    int capacity;                   /* 堆容量 */
} MinHeap;

/* ── 对外接口 ────────────────────────────────────────── */

/* 生成 10万条随机选课记录并写入文件
 * 参数 filename: 输出文件名（二进制格式）
 * 参数 count:    要生成的记录数
 * 返回值: 成功返回实际生成的记录数，失败返回 -1 */
int generate_data_file(const char *filename, int count);

/* 外部排序主入口
 * 对 input_file 中的记录按学号升序排序，结果写入 output_file
 * 参数 input_file:  输入文件路径（二进制格式）
 * 参数 output_file: 输出文件路径（二进制格式）
 * 参数 stats:       输出统计信息
 * 返回值: 成功返回 0，失败返回 -1 */
int external_sort(const char *input_file, const char *output_file, SortStats *stats);

/* 打印统计信息（供CLI调用） */
void print_stats(const SortStats *stats);

/* 验证排序结果：检查文件中的记录是否按学号升序排列
 * 参数 filename: 待验证的排序后文件
 * 参数 stats:    用于输出验证统计
 * 返回值: 有序返回 0，无序返回错误计数 */
int verify_sorted_file(const char *filename);

/* 将二进制记录文件导出为CSV文本文件
 * 参数 bin_file:  二进制输入文件
 * 参数 csv_file:  CSV输出文件
 * 返回值: 成功返回 0，失败返回 -1 */
int export_to_csv(const char *bin_file, const char *csv_file);

/* 打印二进制文件中的前n条记录（调试用） */
void print_first_n_records(const char *filename, int n);

/* ── 内部接口（供自定义规模测试使用） ────────────────── */

/* 阶段一：从输入文件生成初始归并段
 * 返回产生的初段数量，失败返回 -1 */
int generate_initial_runs(const char *input_file, SortStats *stats);

/* 单次K路归并：将 K 个有序输入文件合并为1个有序输出文件
 * 返回合并的记录数 */
int kway_merge_pass(const char **input_files, int K,
                    const char *output_file, SortStats *stats);

/* 清理临时文件目录 */
void cleanup_temp_dir(void);

#endif /* EXTERNAL_SORT_H */
