# Changelog

格式参考 [Keep a Changelog](https://keepachangelog.com/zh-CN/1.1.0/)。

## [Unreleased]

### 新增

- **GitHub Actions CI**：新增 `.github/workflows/ci.yml`，在 `ubuntu-latest` 与 `macos-latest` 上自动执行 `make all`、`make extsort` 与 `make test`。

### 修复

- **AVL 删除重平衡空指针与树损坏**：将 `delete_node()` 改为基于左右子树平衡因子的 `balance_node()`，消除删除后强制 LR/RL 旋转导致的空指针解引用和树结构破坏。
- **未定义行为与编译器警告**：消除 `test.c` 中不兼容函数指针强转（改用 `CourseDB` 统一接口）；`sort_records()` 保护空数组/单元素调用并真正按 `SortKey.priority` 排序；修复 `external_sort.c` 中 `heap_push` 未使用参数警告与 `int` 截断 `long long` 问题。
- **链表与数据模型**：修复 `list_insert()` 未检查重复主键的问题；修正 `list_sort()` 同分按学号升序的反向比较；修复 `generate_records()` 在 `count >= 9000` 时的学号截断碰撞。
- **持久化与交互安全**：用纯 C99 逗号切分替换 POSIX `strtok_r`，保留空字段并精准跳过表头、按实际插入成功数计数；修复 `main.c` 与 `extsort_main.c` 中 `scanf` 未校验、`EOF` 死循环、退出重复/忽略“不保存”选择以及 UTF-8 单字/通配符姓名查询问题。
- **内存分配保护与无 shell 清理**：补充 `malloc`/`calloc`/`realloc` 失败保护（含 `hashmap` `rehash()` 防泄漏）；`cleanup_temp_dir()` 改用 `opendir`/`readdir`/`remove`/`rmdir`，移除 `system("rm -rf ...")`。

### 优化

- **统计算法降维**：将 `stat_course_enrollment`、`stat_student_courses`、`stat_college_distribution` 与 `stat_semester_distribution` 从 $O(N^2)$（及三层循环）优化为 `qsort` 后单遍线性扫描的 $O(N \log N)$。
- **去重与分层**：合并 `linked_list.c` 与 `hashmap.c` 中重复的字段查找逻辑并改为按需动态扩容；将 `batch_delete_expired()` 的交互确认抽离至 `main.c`。

### 测试

- 扩展 `test.c` 为 18 项非交互自动化用例，覆盖链表/AVL/哈希表三端 CRUD 一致性、AVL 连续删除 100 节点不变量验证、`list_sort` 同分排序、`SortKey.priority`、CSV 持久化、万级学号生成与过期删除；新增 `./course_system --test` 入口，接入 `make test`。

### 文档

- 完善 `README.md`：补充 CI 状态徽章、核心功能介绍、完整目录结构以及测试/清理命令。
