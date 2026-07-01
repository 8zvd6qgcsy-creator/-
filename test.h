/* test.h — 测试模块
 * 提供性能对比测试和功能正确性测试 */

#ifndef TEST_H
#define TEST_H

#include "course_db.h"

/* 性能对比测试：分别用链表、AVL 树、哈希表测试
 * 测试插入、查找、删除、遍历、排序的耗时
 * 参数 data_count: 测试数据规模 */
void run_performance_test(int data_count);

/* 功能测试用例：验证增删改查等核心功能的正确性
 * 包含 13 个测试用例（TC01-TC13） */
void run_functional_tests(void);

#endif  /* TEST_H */
