/* external_sort.c — 附加任务2：内存受限环境下的外部排序 核心实现
 *
 * ======================== 算法概述 ========================
 *
 * 本模块实现了一个严格的 K路归并外部排序算法，模拟内存仅能容纳
 * MEMORY_LIMIT(1000) 条记录的场景，对 TOTAL_RECORDS(10万) 条
 * 选课记录按学号进行外部排序。
 *
 * 算法分为两个阶段：
 *
 * 【阶段一：生成初始归并段 (Initial Run Generation)】
 *   - 每次从输入文件读取最多 MEMORY_LIMIT 条记录到内存
 *   - 在内存中使用快速排序（自实现）完成内部排序
 *   - 将排序后的段写入临时文件
 *   - 重复直到所有记录处理完毕
 *   - 产生 initial_runs = ceil(total_records / MEMORY_LIMIT) 个初段
 *
 * 【阶段二：多轮K路归并 (Multi-pass K-way Merge)】
 *   - 使用 K_WAY 路归并（K=10），通过小根堆选取当前最小记录
 *   - 每轮归并：将 K 个有序段合并为 1 个更大的有序段
 *   - 多轮迭代：100段 → 10段 → 1段（共需2轮完整归并）
 *   - 每次归并都需要读取和写入所有记录
 *
 * ====================== I/O 开销分析 ======================
 *
 * 设 N = 总记录数 = 100,000, M = 内存容量 = 1,000, K = 归并路数 = 10
 *
 * 阶段一（生成初段）:
 *   - 读: N 次（从输入文件逐条读取）
 *   - 写: N 次（写入初段临时文件）
 *   - 产生初段数: ceil(N/M) = 100
 *
 * 阶段二（K路归并）:
 *   - 归并轮数: ceil(log_K(100)) = ceil(log_10(100)) = 2
 *   - 每轮: 读 N 次 + 写 N 次
 *   - 总计: 2 × 2N = 4N 次记录级 I/O
 *
 * 总I/O:
 *   - 记录读取次数 = N + 2N = 3N ≈ 300,000
 *   - 记录写入次数 = N + 2N = 3N ≈ 300,000
 *   - 总I/O操作   ≈ 600,000 次记录级读写
 *   - 数据量     ≈ 600,000 × sizeof(CourseRecord) ≈ 120 MB
 *
 * =================== 时间复杂度分析 ===================
 *
 * 阶段一: O( (N/M) × M log M ) = O(N log M) ≈ 100,000 × log₂(1000)
 *        ≈ 100,000 × 10 ≈ 1,000,000 次比较
 *
 * 阶段二: O( log_K(N/M) × N × log K )
 *        ≈ 2 × 100,000 × log₂(10) ≈ 2 × 100,000 × 3.32
 *        ≈ 664,000 次比较（堆操作）
 *
 * 总时间复杂度: O(N log M) ≈ 可接受范围
 *
 * 空间复杂度: O(M) = O(1000) 记录 ≈ 200 KB
 *
 * ====================== 开发环境 ========================
 * 操作系统: macOS (开发) / Windows 11 (验证)
 * 编译器:   GCC / MinGW-w64
 * 语言标准: C99
 * 依赖:     仅C标准库 (stdio.h, stdlib.h, string.h, time.h)
 *           数据结构全部自主实现，不依赖任何第三方库或STL
 */

#include "external_sort.h"
#include "model.h"              /* CourseRecord, generate_records */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <dirent.h>             /* opendir, readdir, closedir */
#include <sys/stat.h>           /* mkdir */
#include <unistd.h>             /* rmdir */

/* ── 内部常量 ─────────────────────────────────────────── */
#define TEMP_DIR        "extsort_tmp"   /* 临时文件目录 */
#define INPUT_BUF_SIZE  (MEMORY_LIMIT / (K_WAY + 1)) /* 每个输入缓冲区大小 */
#define OUTPUT_BUF_SIZE (MEMORY_LIMIT / (K_WAY + 1)) /* 输出缓冲区大小 */
#define MAX_TEMP_FILES  256             /* 最大临时文件数 */

/* ── 内联工具函数 ─────────────────────────────────────── */

/* 比较两个学号，返回 <0 / 0 / >0 */
static inline int cmp_student_id(const char *a, const char *b) {
    return strcmp(a, b);
}

/* 生成临时文件名 */
static void temp_filename(char *buf, int size, int pass, int seq) {
    snprintf(buf, size, TEMP_DIR "/run_p%d_s%d.bin", pass, seq);
}

/* ── 自实现快速排序（用于内部排序） ─────────────────── */

/* 按学号比较两条记录 */
static int record_cmp_by_id(const CourseRecord *a, const CourseRecord *b) {
    return cmp_student_id(a->student_id, b->student_id);
}

/* 快速排序分区函数（三数取中法选pivot） */
static int partition(CourseRecord *arr, int low, int high, long long *comparisons) {
    /* 三数取中 */
    int mid = low + (high - low) / 2;
    if (record_cmp_by_id(&arr[low], &arr[mid]) > 0) {
        CourseRecord tmp = arr[low]; arr[low] = arr[mid]; arr[mid] = tmp;
    }
    if (record_cmp_by_id(&arr[low], &arr[high]) > 0) {
        CourseRecord tmp = arr[low]; arr[low] = arr[high]; arr[high] = tmp;
    }
    if (record_cmp_by_id(&arr[mid], &arr[high]) > 0) {
        CourseRecord tmp = arr[mid]; arr[mid] = arr[high]; arr[high] = tmp;
    }
    /* 将中值 pivot 放到 high-1 位置 */
    CourseRecord pivot = arr[mid];
    arr[mid] = arr[high - 1];
    arr[high - 1] = pivot;

    int i = low, j = high - 1;
    while (1) {
        while (i < high && record_cmp_by_id(&arr[++i], &pivot) < 0) {
            (*comparisons)++;
        }
        while (j > low && record_cmp_by_id(&arr[--j], &pivot) > 0) {
            (*comparisons)++;
        }
        (*comparisons) += 2;  /* 上面的 while 条件中的比较 */
        if (i < j) {
            CourseRecord tmp = arr[i]; arr[i] = arr[j]; arr[j] = tmp;
        } else {
            break;
        }
    }
    /* 将 pivot 放回正确位置 */
    CourseRecord tmp = arr[i]; arr[i] = arr[high - 1]; arr[high - 1] = tmp;
    return i;
}

/* 快速排序（递归） */
static void quicksort_records(CourseRecord *arr, int low, int high, long long *comparisons) {
    if (low + 10 <= high) {  /* 大区间用快排 */
        int pi = partition(arr, low, high, comparisons);
        quicksort_records(arr, low, pi - 1, comparisons);
        quicksort_records(arr, pi + 1, high, comparisons);
    } else if (low < high) {
        /* 小区间用插入排序，减少递归开销 */
        for (int i = low + 1; i <= high; i++) {
            CourseRecord key = arr[i];
            int j = i - 1;
            while (j >= low) {
                (*comparisons)++;
                if (record_cmp_by_id(&arr[j], &key) > 0) {
                    arr[j + 1] = arr[j];
                    j--;
                } else {
                    break;
                }
            }
            arr[j + 1] = key;
        }
    }
}

/* ── 小根堆操作（K路归并核心） ──────────────────────── */

static MinHeap* heap_create(int capacity) {
    if (capacity <= 0) return NULL;
    MinHeap *heap = malloc(sizeof(MinHeap));
    if (!heap) return NULL;
    heap->data = malloc((size_t)(capacity + 1) * sizeof(HeapNode)); /* data[0] 哨兵位 */
    if (!heap->data) { free(heap); return NULL; }
    heap->size = 0;
    heap->capacity = capacity;
    return heap;
}

static void heap_destroy(MinHeap *heap) {
    if (heap) {
        free(heap->data);
        free(heap);
    }
}

static int heap_empty(const MinHeap *heap) {
    return heap->size == 0;
}

/* 堆上浮 */
static void heap_sift_up(MinHeap *heap, int idx, long long *comparisons) {
    HeapNode tmp = heap->data[idx];
    int parent;
    while (idx > 1) {
        parent = idx / 2;
        (*comparisons)++;
        if (cmp_student_id(tmp.record.student_id,
                           heap->data[parent].record.student_id) >= 0)
            break;
        heap->data[idx] = heap->data[parent];
        idx = parent;
    }
    heap->data[idx] = tmp;
}

/* 堆下沉 */
static void heap_sift_down(MinHeap *heap, int idx, long long *comparisons) {
    HeapNode tmp = heap->data[idx];
    int child;
    while (2 * idx <= heap->size) {
        child = 2 * idx;
        if (child < heap->size) {
            (*comparisons)++;
            if (cmp_student_id(heap->data[child].record.student_id,
                               heap->data[child + 1].record.student_id) > 0)
                child++;
        }
        (*comparisons)++;
        if (cmp_student_id(tmp.record.student_id,
                           heap->data[child].record.student_id) <= 0)
            break;
        heap->data[idx] = heap->data[child];
        idx = child;
    }
    heap->data[idx] = tmp;
}

static void heap_push(MinHeap *heap, HeapNode node, long long *comparisons) {
    if (heap->size >= heap->capacity) return;
    heap->data[++heap->size] = node;
    heap_sift_up(heap, heap->size, comparisons);
}

static HeapNode heap_pop(MinHeap *heap, long long *comparisons) {
    HeapNode result = heap->data[1];
    heap->data[1] = heap->data[heap->size--];
    if (heap->size > 0) {
        heap_sift_down(heap, 1, comparisons);
    }
    return result;
}

/* ── 数据生成 ────────────────────────────────────────── */

int generate_data_file(const char *filename, int count) {
    if (count <= 0) return -1;

    printf("[生成数据] 正在生成 %d 条随机选课记录...\n", count);

    int generated = 0;
    CourseRecord *records = generate_records(count, &generated);

    if (!records || generated == 0) {
        fprintf(stderr, "错误: 数据生成失败\n");
        return -1;
    }

    FILE *fp = fopen(filename, "wb");
    if (!fp) {
        fprintf(stderr, "错误: 无法创建文件 %s\n", filename);
        free(records);
        return -1;
    }

    size_t written = fwrite(records, sizeof(CourseRecord), generated, fp);
    fclose(fp);
    free(records);

    printf("[生成数据] 成功: 已将 %zu 条记录写入 %s\n", written, filename);
    printf("[生成数据] 文件大小: %.2f MB\n",
           (double)(written * sizeof(CourseRecord)) / (1024.0 * 1024.0));
    return (int)written;
}

/* ── 阶段一：生成初始归并段 ──────────────────────────── */

/* 创建临时文件目录 */
static int ensure_temp_dir(void) {
    struct stat st = {0};
    if (stat(TEMP_DIR, &st) == -1) {
#ifdef _WIN32
        if (mkdir(TEMP_DIR) != 0) return -1;
#else
        if (mkdir(TEMP_DIR, 0755) != 0) return -1;
#endif
    }
    return 0;
}

/* 删除临时文件目录及其中的所有文件
 * 使用 POSIX 目录操作替代 system()，避免命令注入风险 */
void cleanup_temp_dir(void) {
    DIR *dir = opendir(TEMP_DIR);
    if (!dir) return;  /* 目录不存在则无需清理 */

    struct dirent *entry;
    char path[512];
    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 ||
            strcmp(entry->d_name, "..") == 0) continue;
        snprintf(path, sizeof(path), TEMP_DIR "/%s", entry->d_name);
        if (remove(path) != 0) {
            /* 删除失败时忽略，继续尝试后续文件 */
        }
    }
    closedir(dir);
    rmdir(TEMP_DIR);
}

int generate_initial_runs(const char *input_file, SortStats *stats) {
    printf("\n");
    printf("┌──────────────────────────────────────────────────────┐\n");
    printf("│              阶段一：生成初始归并段                   │\n");
    printf("├──────────────────────────────────────────────────────┤\n");
    printf("│  内存限制: %5d 条记录                                │\n", MEMORY_LIMIT);
    printf("│  每次读入 ≤ %d 条 → 内存排序 → 写入临时文件          │\n", MEMORY_LIMIT);
    printf("└──────────────────────────────────────────────────────┘\n");

    FILE *fin = fopen(input_file, "rb");
    if (!fin) {
        fprintf(stderr, "错误: 无法打开输入文件 %s\n", input_file);
        return -1;
    }

    if (ensure_temp_dir() != 0) {
        fprintf(stderr, "错误: 无法创建临时目录\n");
        fclose(fin);
        return -1;
    }

    CourseRecord *buffer = malloc(MEMORY_LIMIT * sizeof(CourseRecord));
    if (!buffer) {
        fprintf(stderr, "错误: 内存分配失败\n");
        fclose(fin);
        return -1;
    }

    int run_seq = 0;
    while (1) {
        /* 读取最多 MEMORY_LIMIT 条记录 */
        size_t nread = fread(buffer, sizeof(CourseRecord), MEMORY_LIMIT, fin);
        if (nread == 0) break;
        stats->record_reads += nread;

        /* 在内存中快速排序 */
        quicksort_records(buffer, 0, (int)nread - 1, &stats->comparisons);

        /* 写入临时文件 */
        char tname[128];
        temp_filename(tname, sizeof(tname), 0, run_seq);
        FILE *ftmp = fopen(tname, "wb");
        if (!ftmp) {
            fprintf(stderr, "错误: 无法创建临时文件 %s\n", tname);
            free(buffer);
            fclose(fin);
            return -1;
        }
        size_t nwritten = fwrite(buffer, sizeof(CourseRecord), nread, ftmp);
        fclose(ftmp);
        stats->record_writes += nwritten;
        stats->temp_files_created++;
        run_seq++;

        printf("  初段 #%3d: 读取 %4zu 条 → 排序 → 写入 %s (%4zu 条)\n",
               run_seq, nread, tname, nwritten);
    }

    fclose(fin);
    free(buffer);

    stats->initial_runs = run_seq;
    stats->max_temp_files = run_seq;

    printf("  ─────────────────────────────────────────────\n");
    printf("  阶段一完成: 产生 %d 个初始归并段\n", run_seq);
    printf("  本阶段 读: %lld 次, 写: %lld 次, 比较: %lld 次\n",
           stats->record_reads, stats->record_writes, stats->comparisons);

    return run_seq;
}

/* ── 阶段二：K路归并 ──────────────────────────────────── */

/* 单次 K路归并：将 K 个有序输入文件合并为 1 个有序输出文件 */
int kway_merge_pass(const char **input_files, int K,
                           const char *output_file, SortStats *stats) {
    if (K <= 0 || !input_files || !output_file || !stats) return -1;

    /* 打开所有输入文件 */
    FILE **fin = malloc((size_t)K * sizeof(FILE *));
    if (!fin) return -1;
    int *exhausted = calloc((size_t)K, sizeof(int));     /* 标记哪些文件已读完 */
    if (!exhausted) { free(fin); return -1; }
    int open_count = 0;

    for (int i = 0; i < K; i++) {
        fin[i] = fopen(input_files[i], "rb");
        if (fin[i]) open_count++;
        else exhausted[i] = 1;
    }

    if (open_count == 0) {
        free(fin); free(exhausted);
        return 0;
    }

    FILE *fout = fopen(output_file, "wb");
    if (!fout) {
        for (int i = 0; i < K; i++) if (fin[i]) fclose(fin[i]);
        free(fin); free(exhausted);
        return -1;
    }

    /* 输出缓冲区 */
    CourseRecord *out_buf = malloc((size_t)OUTPUT_BUF_SIZE * sizeof(CourseRecord));
    if (!out_buf) {
        for (int i = 0; i < K; i++) if (fin[i]) fclose(fin[i]);
        fclose(fout);
        free(fin); free(exhausted);
        fprintf(stderr, "错误: 输出缓冲区分配失败\n");
        return -1;
    }
    int out_pos = 0;

    /* 初始化小根堆 */
    MinHeap *heap = heap_create(K);
    if (!heap) {
        for (int i = 0; i < K; i++) if (fin[i]) fclose(fin[i]);
        fclose(fout);
        free(out_buf); free(fin); free(exhausted);
        fprintf(stderr, "错误: 堆创建失败\n");
        return -1;
    }
    int records_in_pass = 0;

    /* 从每个输入文件读取第一条记录，插入堆中 */
    for (int i = 0; i < K; i++) {
        if (exhausted[i]) continue;
        CourseRecord rec;
        size_t nr = fread(&rec, sizeof(CourseRecord), 1, fin[i]);
        if (nr == 1) {
            stats->record_reads++;
            HeapNode node;
            node.record = rec;
            node.run_index = i;
            heap_push(heap, node, &stats->comparisons);
        } else {
            exhausted[i] = 1;
            fclose(fin[i]);
        }
    }

    /* 主循环：不断取出最小值，写入输出，并从对应段补充 */
    while (!heap_empty(heap)) {
        HeapNode min_node = heap_pop(heap, &stats->comparisons);

        /* 写入输出缓冲区 */
        out_buf[out_pos++] = min_node.record;
        records_in_pass++;

        /* 缓冲区满了，刷到文件 */
        if (out_pos >= OUTPUT_BUF_SIZE) {
            fwrite(out_buf, sizeof(CourseRecord), out_pos, fout);
            stats->record_writes += out_pos;
            out_pos = 0;
        }

        /* 从同一输入段读取下一条记录 */
        int src = min_node.run_index;
        if (!exhausted[src]) {
            CourseRecord rec;
            size_t nr = fread(&rec, sizeof(CourseRecord), 1, fin[src]);
            if (nr == 1) {
                stats->record_reads++;
                HeapNode node;
                node.record = rec;
                node.run_index = src;
                heap_push(heap, node, &stats->comparisons);
            } else {
                exhausted[src] = 1;
                fclose(fin[src]);
            }
        }
    }

    /* 刷新输出缓冲区剩余记录 */
    if (out_pos > 0) {
        fwrite(out_buf, sizeof(CourseRecord), out_pos, fout);
        stats->record_writes += out_pos;
    }

    /* 清理 */
    fclose(fout);
    /* 关闭可能未关闭的输入文件 */
    for (int i = 0; i < K; i++) {
        if (!exhausted[i] && fin[i]) fclose(fin[i]);
    }
    heap_destroy(heap);
    free(out_buf);
    free(fin);
    free(exhausted);

    return records_in_pass;
}

/* 多轮K路归并主循环 */
static int merge_phase(int num_runs, const char *output_file, SortStats *stats) {
    printf("\n");
    printf("┌──────────────────────────────────────────────────────┐\n");
    printf("│              阶段二：K路归并排序                      │\n");
    printf("├──────────────────────────────────────────────────────┤\n");
    printf("│  归并路数: K = %d                                     │\n", K_WAY);
    printf("│  输入缓冲区/路: %d 条                                 │\n", INPUT_BUF_SIZE);
    printf("│  输出缓冲区: %d 条                                    │\n", OUTPUT_BUF_SIZE);
    printf("│  初始段数: %d                                         │\n", num_runs);
    printf("└──────────────────────────────────────────────────────┘\n");

    int current_pass = 1;
    int current_runs = num_runs;        /* 当前段数 */
    int pass_reads_base  = stats->record_reads;   /* 本轮开始时的读数 */
    int pass_writes_base = stats->record_writes;  /* 本轮开始时的写数 */

    /* 多轮归并：每轮将 K 段合并为 1 段 */
    while (current_runs > 1) {
        /* 计算本轮需处理的组数 */
        int groups = (current_runs + K_WAY - 1) / K_WAY; /* ceil(cur/K) */
        int new_runs = 0;              /* 本轮产生的新段数 */
        int pass_num = current_pass;   /* 当前是第几轮归并 */

        printf("\n  ── 第 %d 轮归并 ──────────────────────────────\n", pass_num);
        printf("  输入段数: %d, 归并组数: %d (每组最多 %d 路)\n",
               current_runs, groups, K_WAY);

        int run_idx = 0;  /* 当前处理的段序号 */
        for (int g = 0; g < groups; g++) {
            /* 确定本组包含的段数 */
            int group_k = (g == groups - 1) ?
                (current_runs - run_idx) : K_WAY;
            if (group_k > K_WAY) group_k = K_WAY;

            /* 收集本组的输入文件名 */
            const char **input_files = malloc((size_t)group_k * sizeof(char *));
            char **file_names = malloc((size_t)group_k * sizeof(char *));
            if (!input_files || !file_names) {
                fprintf(stderr, "错误: 内存分配失败\n");
                free(input_files); free(file_names);
                return -1;
            }
            int alloc_ok = 1;
            for (int k = 0; k < group_k; k++) {
                file_names[k] = malloc(128);
                if (!file_names[k]) { alloc_ok = 0; break; }
                temp_filename(file_names[k], 128, pass_num - 1, run_idx);
                input_files[k] = file_names[k];
                run_idx++;
            }
            if (!alloc_ok) {
                fprintf(stderr, "错误: 文件名分配失败\n");
                for (int k = 0; k < group_k; k++) free(file_names[k]);
                free(file_names); free(input_files);
                return -1;
            }

            /* 输出文件名 */
            char out_name[128];
            temp_filename(out_name, sizeof(out_name), pass_num, new_runs);

            /* 执行K路归并 */
            int merged = kway_merge_pass(input_files, group_k,
                                         out_name, stats);
            printf("  组 #%d: %d 路归并 → %s (%d 条)\n",
                   g + 1, group_k, out_name, merged);

            stats->temp_files_created++;
            new_runs++;

            /* 释放文件名内存 */
            for (int k = 0; k < group_k; k++) free(file_names[k]);
            free(file_names);
            free(input_files);

            if (merged == 0) {
                fprintf(stderr, "错误: 归并失败\n");
                return -1;
            }
        }

        /* 删除旧临时文件 */
        for (int i = 0; i < current_runs; i++) {
            char old_name[128];
            temp_filename(old_name, sizeof(old_name), pass_num - 1, i);
            remove(old_name);
        }

        /* 统计本轮I/O */
        long long round_reads  = stats->record_reads - pass_reads_base;
        long long round_writes = stats->record_writes - pass_writes_base;

        printf("  ─────────────────────────────────────────────\n");
        printf("  第 %d 轮完成: 输入 %d 段 → 输出 %d 段\n",
               pass_num, current_runs, new_runs);
        printf("  本轮 读: %lld 次, 写: %lld 次\n", round_reads, round_writes);
        printf("  当前临时文件数: %d\n", new_runs);

        pass_reads_base  = stats->record_reads;
        pass_writes_base = stats->record_writes;
        current_runs = new_runs;
        current_pass++;
        stats->merge_passes++;

        if (new_runs > stats->max_temp_files) {
            stats->max_temp_files = new_runs;
        }
    }

    /* 最后一段即为最终结果，重命名为输出文件 */
    char final_name[128];
    temp_filename(final_name, sizeof(final_name), current_pass - 1, 0);
    if (rename(final_name, output_file) != 0) {
        /* rename 跨文件系统可能失败，尝试复制 */
        FILE *fsrc = fopen(final_name, "rb");
        FILE *fdst = fopen(output_file, "wb");
        if (fsrc && fdst) {
            CourseRecord rec;
            while (fread(&rec, sizeof(CourseRecord), 1, fsrc) == 1) {
                fwrite(&rec, sizeof(CourseRecord), 1, fdst);
            }
            fclose(fsrc); fclose(fdst);
            remove(final_name);
        } else {
            fprintf(stderr, "错误: 无法将最终结果复制到 %s\n", output_file);
            if (fsrc) fclose(fsrc);
            if (fdst) fclose(fdst);
            return -1;
        }
    }

    printf("\n  ═══ 归并完成: 经过 %d 轮归并，产生最终有序文件 ═══\n",
           stats->merge_passes);
    return 0;
}

/* ── 外部排序主入口 ──────────────────────────────────── */

int external_sort(const char *input_file, const char *output_file, SortStats *stats) {
    /* 初始化统计信息 */
    memset(stats, 0, sizeof(SortStats));

    printf("\n");
    printf("╔══════════════════════════════════════════════════════════╗\n");
    printf("║     附加任务2：内存受限环境下的外部排序                   ║\n");
    printf("║     K路归并排序 — 内存限制 %d 条，数据总量 %d 条       ║\n",
           MEMORY_LIMIT, TOTAL_RECORDS);
    printf("╚══════════════════════════════════════════════════════════╝\n");

    clock_t start = clock();

    /* 阶段一：生成初始归并段 */
    int num_runs = generate_initial_runs(input_file, stats);
    if (num_runs <= 0) {
        fprintf(stderr, "错误: 初始归并段生成失败\n");
        return -1;
    }

    /* 阶段二：多轮K路归并 */
    if (merge_phase(num_runs, output_file, stats) != 0) {
        fprintf(stderr, "错误: 归并阶段失败\n");
        cleanup_temp_dir();
        return -1;
    }

    /* 清理临时文件 */
    cleanup_temp_dir();

    stats->elapsed_seconds = (double)(clock() - start) / CLOCKS_PER_SEC;
    stats->total_records = TOTAL_RECORDS;

    /* 输出最终统计 */
    print_stats(stats);

    return 0;
}

/* ── 统计信息输出 ─────────────────────────────────────── */

void print_stats(const SortStats *stats) {
    printf("\n");
    printf("╔══════════════════════════════════════════════════════════╗\n");
    printf("║                排序过程统计信息                          ║\n");
    printf("╠══════════════════════════════════════════════════════════╣\n");
    printf("║  总记录数:          %8d                              ║\n",
           stats->total_records);
    printf("║  内存限制:          %8d 条/次                         ║\n",
           MEMORY_LIMIT);
    printf("║  归并路数:          K = %d                             ║\n",
           K_WAY);
    printf("║────────────────────────────────────────────────────────║\n");
    printf("║  初始归并段数:      %8d                              ║\n",
           stats->initial_runs);
    printf("║  归并轮数 (Pass):   %8d                              ║\n",
           stats->merge_passes);
    printf("║  临时文件总数:      %8d                              ║\n",
           stats->temp_files_created);
    printf("║  峰值临时文件数:    %8d                              ║\n",
           stats->max_temp_files);
    printf("║────────────────────────────────────────────────────────║\n");
    printf("║  记录读取次数:      %8lld                            ║\n",
           stats->record_reads);
    printf("║  记录写入次数:      %8lld                            ║\n",
           stats->record_writes);
    printf("║  总I/O次数:         %8lld                            ║\n",
           stats->record_reads + stats->record_writes);
    printf("║  总I/O数据量:       %8.2f MB                         ║\n",
           (double)((stats->record_reads + stats->record_writes) *
                    sizeof(CourseRecord)) / (1024.0 * 1024.0));
    printf("║────────────────────────────────────────────────────────║\n");
    printf("║  比较次数:          %8lld                            ║\n",
           stats->comparisons);
    printf("║  总耗时:            %8.3f 秒                         ║\n",
           stats->elapsed_seconds);
    printf("╠══════════════════════════════════════════════════════════╣\n");

    /* 复杂度分析 */
    printf("║  复杂度分析:                                            ║\n");
    printf("║    阶段一 O(N log M): N=100k, M=1000                    ║\n");
    printf("║    阶段二 O(N log K × passes): passes=%d                ║\n",
           stats->merge_passes);
    printf("║    总时间复杂度: O(N log N) ≈ O(%.0f万) 次比较         ║\n",
           (double)stats->comparisons / 10000.0);
    printf("║    空间复杂度: O(M) = O(%d) 条记录                     ║\n",
           MEMORY_LIMIT);
    printf("║    I/O复杂度: O(N × (1 + log_K(N/M)))                  ║\n");
    printf("╚══════════════════════════════════════════════════════════╝\n");
}

/* ── 验证排序结果 ─────────────────────────────────────── */

int verify_sorted_file(const char *filename) {
    FILE *fp = fopen(filename, "rb");
    if (!fp) {
        fprintf(stderr, "错误: 无法打开文件 %s 进行验证\n", filename);
        return -1;
    }

    printf("\n[验证] 正在检查排序结果...\n");

    CourseRecord prev, curr;
    int total = 0, errors = 0;
    int has_prev = 0;

    while (fread(&curr, sizeof(CourseRecord), 1, fp) == 1) {
        total++;
        if (has_prev) {
            if (cmp_student_id(prev.student_id, curr.student_id) > 0) {
                if (errors < 10) {  /* 只显示前10个错误 */
                    printf("  ✗ 无序: 学号 %s > 学号 %s (记录 #%d)\n",
                           prev.student_id, curr.student_id, total);
                }
                errors++;
            }
        }
        prev = curr;
        has_prev = 1;
    }
    fclose(fp);

    if (errors == 0) {
        printf("[验证] ✅ 通过! 共 %d 条记录，全部按学号升序排列\n", total);
    } else {
        printf("[验证] ❌ 发现 %d 处顺序错误（共 %d 条记录）\n", errors, total);
    }
    return errors;
}

/* ── CSV导出 ──────────────────────────────────────────── */

int export_to_csv(const char *bin_file, const char *csv_file) {
    FILE *fin = fopen(bin_file, "rb");
    if (!fin) {
        fprintf(stderr, "错误: 无法打开源文件 %s\n", bin_file);
        return -1;
    }
    FILE *fout = fopen(csv_file, "w");
    if (!fout) {
        fprintf(stderr, "错误: 无法创建CSV文件 %s\n", csv_file);
        fclose(fin);
        return -1;
    }

    /* CSV表头 */
    fprintf(fout, "学号,姓名,学院,课程编号,课程名称,学分,学期,选课日期,成绩\n");

    CourseRecord rec;
    int count = 0;
    while (fread(&rec, sizeof(CourseRecord), 1, fin) == 1) {
        fprintf(fout, "%s,%s,%s,%s,%s,%.1f,%s,%s,%d\n",
                rec.student_id, rec.name, rec.college,
                rec.course_id, rec.course_name, rec.credit,
                rec.semester, rec.enroll_date, rec.score);
        count++;
    }
    fclose(fin);
    fclose(fout);
    printf("[导出] 已将 %d 条记录导出至 %s\n", count, csv_file);
    return 0;
}

/* ── 打印前N条记录（调试/预览用） ────────────────────── */

void print_first_n_records(const char *filename, int n) {
    FILE *fp = fopen(filename, "rb");
    if (!fp) {
        printf("无法打开文件: %s\n", filename);
        return;
    }

    printf("\n");
    printf("%-14s %-6s %-22s %-10s %-22s %4s %-8s %-11s %3s\n",
           "学号","姓名","学院","课程编号","课程名称","学分","学期","选课日期","成绩");
    printf("────────────────────────────────────────────────────────────────────────────────────────────\n");

    CourseRecord rec;
    int count = 0;
    while (fread(&rec, sizeof(CourseRecord), 1, fp) == 1 && count < n) {
        print_record(&rec);
        count++;
    }
    fclose(fp);
    printf("... (共显示 %d 条)\n", count);
}
