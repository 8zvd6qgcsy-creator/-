/* model.h — 数据模型定义
 * 定义选课记录结构体 CourseRecord 及相关的工具函数声明 */

#ifndef MODEL_H           /* 头文件保护：如果 MODEL_H 未定义 */
#define MODEL_H           /* 定义 MODEL_H，防止重复包含 */

/* 选课记录结构体：存储一条完整的选课信息 */
typedef struct {
    char student_id[13];      /* 学号，最长12位，+1给'\0' */
    char name[32];            /* 学生姓名，最长31个字符 */
    char college[64];         /* 所在学院，最长63个字符 */
    char course_id[9];        /* 课程编号，最长8位，+1给'\0' */
    char course_name[64];     /* 课程名称，最长63个字符 */
    float credit;             /* 学分，浮点数，如 3.5 */
    char semester[8];         /* 选课学期，格式 YYYY-NN，如 "2024-01" */
    char enroll_date[11];     /* 选课日期，格式 YYYY-MM-DD，如 "2024-09-01" */
    int score;                /* 成绩，范围 0-100 */
} CourseRecord;

/* 生成指定数量的随机选课记录
 * 参数 count: 要生成的数量
 * 参数 out_count: 输出实际生成的数量
 * 返回值: 指向 malloc 分配的 CourseRecord 数组的指针，调用者需要 free */
CourseRecord* generate_records(int count, int *out_count);

/* 打印单条选课记录到标准输出，按格式化列对齐 */
void print_record(const CourseRecord *r);

/* 根据学号和课程编号生成复合主键
 * 格式: "学号_课程编号"，如 "202401011234_CS300101"
 * 参数 sid: 学号字符串
 * 参数 cid: 课程编号字符串
 * 参数 key_buf: 输出缓冲区
 * 参数 buf_size: 缓冲区大小 */
void make_key(const char *sid, const char *cid, char *key_buf, int buf_size);

#endif  /* MODEL_H */
