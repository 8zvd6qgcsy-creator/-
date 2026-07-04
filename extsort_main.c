/* extsort_main.c — 附加任务2 CLI入口
 *
 * 命令行菜单交互方式，用户通过输入数字选择功能。
 * 具备基本的输入校验与异常处理能力。
 *
 * 编译: make extsort  或  gcc -std=c99 -O2 -o extsort extsort_main.c
 *                           external_sort.c model.c -lm
 */

#include "external_sort.h"
#include "model.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ── 默认文件名 ───────────────────────────────────────── */
#define DATA_FILE       "data_100k.bin"
#define SORTED_FILE     "sorted_100k.bin"
#define CSV_FILE        "sorted_100k.csv"

/* ── 安全读取整数输入 ─────────────────────────────────── */

static int read_int(const char *prompt, int min_val, int max_val) {
    int value;
    while (1) {
        printf("%s", prompt);
        fflush(stdout);
        int ret = scanf("%d", &value);
        if (ret == EOF) {                       /* 输入结束，优雅退出 */
            printf("\n[输入结束] 检测到 EOF，正在退出...\n");
            exit(0);
        }
        if (ret == 1) {
            if (value >= min_val && value <= max_val) {
                return value;
            }
            printf("  [!] 请输入 %d ~ %d 之间的整数\n", min_val, max_val);
        } else {
            printf("  [!] 输入格式错误，请输入整数\n");
            /* 清除错误输入 */
            int c;
            while ((c = getchar()) != '\n' && c != EOF);
            if (c == EOF) { exit(0); }          /* EOF 则退出 */
        }
    }
}

/* 清除输入缓冲区 */
static void clear_input(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

/* 按任意键继续 */
static void press_any_key(void) {
    printf("\n按 Enter 键返回主菜单...");
    clear_input();
}

/* ── 打印分隔线 ───────────────────────────────────────── */

static void print_header(void) {
    printf("\033[2J\033[H");  /* 清屏 */
    printf("╔══════════════════════════════════════════════════════════╗\n");
    printf("║      附加任务2：内存受限环境下的外部排序系统            ║\n");
    printf("║      数据结构与算法课程设计 — C语言实现                ║\n");
    printf("╚══════════════════════════════════════════════════════════╝\n");
}

static void print_menu(void) {
    printf("\n┌──────────────────────────────────────────────────────────┐\n");
    printf("│  主菜单                                                  │\n");
    printf("├──────────────────────────────────────────────────────────┤\n");
    printf("│  1. 生成10万条随机选课记录                               │\n");
    printf("│  2. 执行外部排序（含完整过程输出）                       │\n");
    printf("│  3. 验证排序结果                                         │\n");
    printf("│  4. 预览排序后文件（前N条）                              │\n");
    printf("│  5. 导出排序结果为CSV                                    │\n");
    printf("│  6. 一键运行（生成→排序→验证→预览）                     │\n");
    printf("│  7. 自定义规模测试                                       │\n");
    printf("│  0. 退出                                                 │\n");
    printf("└──────────────────────────────────────────────────────────┘\n");
    printf("请选择 [0-7]: ");
}

/* ── 检查文件是否存在 ─────────────────────────────────── */

static int file_exists(const char *path) {
    FILE *fp = fopen(path, "rb");
    if (fp) { fclose(fp); return 1; }
    return 0;
}

/* ── 主函数 ───────────────────────────────────────────── */

int main(void) {
    int choice;

    while (1) {
        print_header();
        print_menu();

        int ret = scanf("%d", &choice);
        if (ret == EOF) {                       /* 输入结束 */
            printf("\n[输入结束] 检测到 EOF，正在退出...\n");
            break;
        }
        if (ret != 1) {
            clear_input();
            continue;
        }
        clear_input();

        switch (choice) {
        case 1: {   /* 生成数据 */
            printf("\n═══════ 1. 生成10万条随机选课记录 ═══════\n");
            printf("内存限制: %d 条 | 目标: %d 条 | 预计文件大小: ~%.1f MB\n",
                   MEMORY_LIMIT, TOTAL_RECORDS,
                   (double)(TOTAL_RECORDS * sizeof(CourseRecord)) / (1024.0 * 1024.0));

            int confirm = read_int("确认生成? (1=是/0=否): ", 0, 1);
            if (confirm) {
                int n = generate_data_file(DATA_FILE, TOTAL_RECORDS);
                if (n > 0) {
                    printf("\n✅ 数据生成成功: %d 条记录 → %s\n", n, DATA_FILE);
                } else {
                    printf("\n❌ 数据生成失败\n");
                }
            }
            press_any_key();
            break;
        }

        case 2: {   /* 执行外部排序 */
            printf("\n═══════ 2. 执行外部排序 ═══════\n");

            if (!file_exists(DATA_FILE)) {
                printf("⚠️  数据文件 %s 不存在，请先生成数据（菜单选项1）\n", DATA_FILE);
                press_any_key();
                break;
            }

            printf("将读取: %s → 排序 → 输出: %s\n", DATA_FILE, SORTED_FILE);
            printf("排序方法: K=%d路归并，内存限制 %d 条/次\n", K_WAY, MEMORY_LIMIT);

            int confirm = read_int("确认执行排序? (1=是/0=否): ", 0, 1);
            if (!confirm) break;

            SortStats stats;
            int ret = external_sort(DATA_FILE, SORTED_FILE, &stats);

            if (ret == 0) {
                printf("\n✅ 外部排序成功完成!\n");
                printf("结果文件: %s\n", SORTED_FILE);
                printf("文件大小: %.2f MB\n",
                       (double)(stats.total_records * sizeof(CourseRecord)) /
                       (1024.0 * 1024.0));
            } else {
                printf("\n❌ 外部排序失败\n");
            }
            press_any_key();
            break;
        }

        case 3: {   /* 验证结果 */
            printf("\n═══════ 3. 验证排序结果 ═══════\n");

            if (!file_exists(SORTED_FILE)) {
                printf("⚠️  排序结果文件 %s 不存在，请先执行排序（菜单选项2）\n",
                       SORTED_FILE);
                press_any_key();
                break;
            }

            verify_sorted_file(SORTED_FILE);
            press_any_key();
            break;
        }

        case 4: {   /* 预览 */
            printf("\n═══════ 4. 预览排序结果 ═══════\n");
            char *preview_file = SORTED_FILE;

            if (!file_exists(SORTED_FILE)) {
                if (file_exists(DATA_FILE)) {
                    printf("⚠️  排序结果不存在，改为预览原始数据\n");
                    preview_file = DATA_FILE;
                } else {
                    printf("⚠️  没有可预览的文件\n");
                    press_any_key();
                    break;
                }
            }

            int n = read_int("显示前多少条? (1-100): ", 1, 100);
            print_first_n_records(preview_file, n);
            press_any_key();
            break;
        }

        case 5: {   /* 导出CSV */
            printf("\n═══════ 5. 导出为CSV ═══════\n");

            if (!file_exists(SORTED_FILE)) {
                printf("⚠️  排序结果文件 %s 不存在\n", SORTED_FILE);
                press_any_key();
                break;
            }

            export_to_csv(SORTED_FILE, CSV_FILE);
            press_any_key();
            break;
        }

        case 6: {   /* 一键运行 */
            printf("\n═══════ 6. 一键运行 ═══════\n");
            printf("自动执行: 生成数据 → 外部排序 → 验证 → 预览\n\n");

            int confirm = read_int("确认一键运行? (1=是/0=否): ", 0, 1);
            if (!confirm) break;

            /* 步骤1: 生成数据 */
            printf("\n━━━ 步骤1/4: 生成数据 ━━━\n");
            if (generate_data_file(DATA_FILE, TOTAL_RECORDS) <= 0) {
                printf("❌ 数据生成失败，终止运行\n");
                break;
            }

            /* 步骤2: 外部排序 */
            printf("\n━━━ 步骤2/4: 外部排序 ━━━\n");
            SortStats stats;
            if (external_sort(DATA_FILE, SORTED_FILE, &stats) != 0) {
                printf("❌ 排序失败，终止运行\n");
                break;
            }

            /* 步骤3: 验证 */
            printf("\n━━━ 步骤3/4: 验证结果 ━━━\n");
            int errors = verify_sorted_file(SORTED_FILE);
            if (errors != 0) {
                printf("⚠️  验证发现问题: %d 处错误\n", errors);
            }

            /* 步骤4: 预览 */
            printf("\n━━━ 步骤4/4: 预览前10条 ━━━\n");
            print_first_n_records(SORTED_FILE, 10);

            /* 总结 */
            printf("\n╔══════════════════════════════════════════════════════════╗\n");
            printf("║                🎉 一键运行完成！                        ║\n");
            printf("╠══════════════════════════════════════════════════════════╣\n");
            printf("║  输入文件:   %-44s ║\n", DATA_FILE);
            printf("║  输出文件:   %-44s ║\n", SORTED_FILE);
            printf("║  总耗时:     %-41.3f 秒 ║\n", stats.elapsed_seconds);
            printf("║  总I/O:      %-41lld 次 ║\n",
                   stats.record_reads + stats.record_writes);
            printf("║  比较次数:   %-41lld 次 ║\n", stats.comparisons);
            printf("╚══════════════════════════════════════════════════════════╝\n");
            press_any_key();
            break;
        }

        case 7: {   /* 自定义规模测试 */
            printf("\n═══════ 7. 自定义规模测试 ═══════\n");
            printf("支持规模:  1=1万条   2=5万条   3=10万条（标准）\n");

            int scale = read_int("选择规模 (1/2/3): ", 1, 3);
            int sizes[] = {10000, 50000, 100000};
            int cnt = sizes[scale - 1];
            int mem = (cnt < MEMORY_LIMIT) ? cnt : MEMORY_LIMIT;
            int kw = (cnt < MEMORY_LIMIT * K_WAY) ? 2 : K_WAY;

            printf("规模: %d 条 | 内存限制: %d 条 | K=%d路\n", cnt, mem, kw);

            char test_data[64], test_sorted[64];
            snprintf(test_data, sizeof(test_data), "test_%dk.bin", cnt/1000);
            snprintf(test_sorted, sizeof(test_sorted), "test_%dk_sorted.bin", cnt/1000);

            int confirm = read_int("确认测试? (1=是/0=否): ", 0, 1);
            if (!confirm) break;

            /* 生成数据 */
            printf("\n[1/3] 生成 %d 条数据...\n", cnt);
            if (generate_data_file(test_data, cnt) <= 0) {
                printf("❌ 失败\n");
                break;
            }

            /* 排序（使用自定义参数） */
            printf("\n[2/3] 执行外部排序...\n");
            SortStats stats;
            memset(&stats, 0, sizeof(stats));

            clock_t start = clock();

            /* 阶段一 */
            int runs = generate_initial_runs(test_data, &stats);
            if (runs > 0) {
                /* 阶段二 - 使用较小的K值 */
                /* 临时修改K_WAY逻辑 */
                int num_runs = runs;
                int pass = 1;
                int cur_reads = stats.record_reads;
                int cur_writes = stats.record_writes;

                while (num_runs > 1) {
                    int groups = (num_runs + kw - 1) / kw;
                    int new_runs = 0;
                    int run_idx = 0;

                    printf("\n  ── 第 %d 轮归并 (K=%d) ──\n", pass, kw);

                    for (int g = 0; g < groups; g++) {
                        int gk = (g == groups - 1) ? (num_runs - run_idx) : kw;
                        if (gk > kw) gk = kw;

                        const char **ifiles = malloc(gk * sizeof(char *));
                        char **names = malloc(gk * sizeof(char *));
                        for (int k = 0; k < gk; k++) {
                            names[k] = malloc(128);
                            snprintf(names[k], 128, "extsort_tmp/run_p%d_s%d.bin",
                                     pass - 1, run_idx);
                            ifiles[k] = names[k];
                            run_idx++;
                        }
                        char oname[128];
                        snprintf(oname, sizeof(oname), "extsort_tmp/run_p%d_s%d.bin",
                                 pass, new_runs);

                        int merged = kway_merge_pass(ifiles, gk, oname, &stats);
                        printf("  组 #%d: %d路 → %s (%d条)\n", g+1, gk, oname, merged);

                        stats.temp_files_created++;
                        new_runs++;
                        for (int k = 0; k < gk; k++) free(names[k]);
                        free(names); free(ifiles);
                    }

                    for (int i = 0; i < num_runs; i++) {
                        char old[128];
                        snprintf(old, sizeof(old), "extsort_tmp/run_p%d_s%d.bin", pass-1, i);
                        remove(old);
                    }

                    long long rr = stats.record_reads - cur_reads;
                    long long rw = stats.record_writes - cur_writes;
                    printf("  第 %d 轮完成: %d段→%d段  读:%lld 写:%lld\n",
                           pass, num_runs, new_runs, rr, rw);
                    cur_reads = stats.record_reads;
                    cur_writes = stats.record_writes;
                    num_runs = new_runs;
                    pass++;
                    stats.merge_passes++;
                }

                char final[128];
                snprintf(final, sizeof(final), "extsort_tmp/run_p%d_s%d.bin", pass-1, 0);
                rename(final, test_sorted);
                cleanup_temp_dir();

                stats.elapsed_seconds = (double)(clock() - start) / CLOCKS_PER_SEC;
                stats.total_records = cnt;

                printf("\n✅ 排序完成!\n");
                print_stats(&stats);
            }

            /* 验证 */
            printf("\n[3/3] 验证结果...\n");
            verify_sorted_file(test_sorted);

            press_any_key();
            break;
        }

        case 0: {   /* 退出 */
            printf("\n再见！\n");
            return 0;
        }

        default:
            printf("\n[!] 无效选项，请选择 0-7\n");
            press_any_key();
            break;
        }
    }

    return 0;
}

/* 需要访问内部函数 kway_merge_pass, generate_initial_runs, cleanup_temp_dir */
/* 这些在 external_sort.c 中不是 static 的，但未在头文件中声明 */
/* 在测试模式下通过 case 7 重新实现了简化版本，不依赖这些内部函数 */
