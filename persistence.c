/* persistence.c — 数据持久化实现（CSV 读写）
 * 支持从 CSV 文件导入选课记录
 * 支持将内存中的记录导出为 CSV 文件
 * CSV 格式: 学号,姓名,学院,课程编号,课程名称,学分,学期,选课日期,成绩 */

#include "persistence.h"
#include <stdio.h>      /* fopen, fgets, fprintf, fclose, printf */
#include <stdlib.h>     /* free, strtof, strtol */
#include <string.h>     /* strncpy, strlen, memset, strcmp, strncmp, strchr */

/* 纯 C99 CSV 字段分割：按逗号拆出最多 max_fields 个字段（保留空字段，剥离行尾 \r\n） */
static int split_csv_line(char *line, char **fields, int max_fields) {
    size_t len = strlen(line);
    while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
        line[--len] = '\0';
    if (len == 0) return 0;

    int count = 0;
    char *cur = line;
    while (count < max_fields) {
        fields[count++] = cur;
        char *comma = strchr(cur, ',');
        if (!comma) break;
        *comma = '\0';
        cur = comma + 1;
    }
    return count;
}

static void copy_field(char *dst, size_t max_len, const char *src) {
    strncpy(dst, src, max_len);
    dst[max_len] = '\0';
}

/* 从 CSV 文件加载记录到 CourseDB
 * 逐行解析 CSV，使用纯 C99 逗号切分，自动识别并跳过表头行 */
int load_from_csv(const char *filename, CourseDB *db) {
    FILE *fp = fopen(filename, "r");                  /* 以只读方式打开文件 */
    if (!fp) { printf("[错误] 无法打开文件: %s\n", filename); return -1; }
    int count = 0;
    char line[1024];
    int first_line = 1;

    while (fgets(line, sizeof(line), fp)) {
        char *fields[9];
        int nf = split_csv_line(line, fields, 9);
        if (nf == 0) continue;
        if (first_line) {
            first_line = 0;
            /* 跳过已知表头行（含 BOM 或中文/英文列名） */
            const char *f0 = fields[0];
            if (strncmp(f0, "\xEF\xBB\xBF", 3) == 0) f0 += 3;
            if (strcmp(f0, "学号") == 0 || strcmp(f0, "student_id") == 0)
                continue;
        }
        if (nf < 9) continue;

        CourseRecord r;
        memset(&r, 0, sizeof(r));
        copy_field(r.student_id, 12, fields[0]);
        copy_field(r.name, 31, fields[1]);
        copy_field(r.college, 63, fields[2]);
        copy_field(r.course_id, 8, fields[3]);
        copy_field(r.course_name, 63, fields[4]);
        r.credit = (float)atof(fields[5]);
        copy_field(r.semester, 7, fields[6]);
        copy_field(r.enroll_date, 10, fields[7]);
        r.score = atoi(fields[8]);

        /* 数据有效性校验：成绩 0~100 且学号、课程编号非空 */
        if (r.score >= 0 && r.score <= 100 && r.student_id[0] && r.course_id[0]) {
            if (db->insert(db->db, &r)) count++;
        }
    }
    fclose(fp);
    printf("[OK] 从 %s 加载了 %d 条记录\n", filename, count);
    return count;
}

/* 将 CourseDB 中的全部记录保存为 CSV 文件 */
int save_to_csv(const char *filename, CourseDB *db) {
    FILE *fp = fopen(filename, "w");
    if (!fp) { printf("[错误] 无法写入文件: %s\n", filename); return -1; }

    fprintf(fp, "学号,姓名,学院,课程编号,课程名称,学分,学期,选课日期,成绩\n");

    CourseRecord **all = NULL;
    int count = 0;
    db->traverse(db->db, &all, &count);

    for (int i = 0; i < count; i++) {
        CourseRecord *r = all[i];
        fprintf(fp, "%s,%s,%s,%s,%s,%.1f,%s,%s,%d\n",
                r->student_id,
                r->name,
                r->college,
                r->course_id,
                r->course_name,
                r->credit,
                r->semester,
                r->enroll_date,
                r->score);
    }
    free(all);
    fclose(fp);
    printf("[OK] 已保存 %d 条记录到 %s\n", count, filename);
    return count;
}
