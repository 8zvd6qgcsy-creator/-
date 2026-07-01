/* persistence.h — 数据持久化（CSV 文件读写）
 * 将 CourseDB 中的记录导出为 CSV 文件
 * 从 CSV 文件中读取记录并导入到 CourseDB */

#ifndef PERSISTENCE_H
#define PERSISTENCE_H

#include "model.h"
#include "course_db.h"

/* 从 CSV 文件加载记录到 CourseDB
 * 参数 filename: CSV 文件路径
 * 参数 db: 目标数据库
 * 返回值: 成功加载的记录数量，失败返回 -1
 * 文件格式: 学号,姓名,学院,课程编号,课程名称,学分,学期,选课日期,成绩 */
int load_from_csv(const char *filename, CourseDB *db);

/* 将 CourseDB 中的所有记录保存为 CSV 文件
 * 参数 filename: 目标 CSV 文件路径
 * 参数 db: 源数据库
 * 返回值: 成功保存的记录数量，失败返回 -1 */
int save_to_csv(const char *filename, CourseDB *db);

#endif  /* PERSISTENCE_H */
