# 校园选课记录检索与大数据分析系统

数据结构与算法课程设计 — C语言实现

## 项目结构

```
course_system/
├── main.c              # 主程序 CLI 入口（任务1-6）
├── extsort_main.c      # 附加任务2 CLI 入口（外部排序）
├── external_sort.h/c   # 附加任务2：K路归并外部排序
├── model.h/c           # 数据模型 & 随机数据生成
├── linked_list.h/c     # 双向链表实现
├── avl_tree.h/c        # AVL树实现
├── hashmap.h/c         # 哈希表实现
├── course_db.h/c       # 统一接口层
├── persistence.h/c     # 数据持久化（CSV）
├── service.h/c         # 业务逻辑层
├── test.h/c            # 测试模块
└── Makefile            # 构建文件
```

## 编译 & 运行

```bash
# 主程序（任务1-6）
make && ./course_system

# 外部排序（附加任务2）
make extsort && ./extsort
```

## 附加任务2：内存受限环境下的外部排序

- 10万条选课记录按学号外部排序
- 内存限制：1000条/次
- K=10路归并排序
- 总I/O：600,000次记录级读写
- 验证：100% 正确

## 开发环境

- 语言：C99
- 编译器：GCC / MinGW-w64
- 无第三方依赖，所有数据结构自主实现

## 运行示例

在仓库根目录执行（需要 GCC / MinGW-w64 与 Make）：

```bash
# 构建并运行主程序（任务 1-6），按终端菜单提示操作
make
./course_system

# 构建并运行外部排序程序（附加任务 2）
make extsort
./extsort
```

## 测试方法

Makefile 提供了 `test` 目标，它会先构建主程序，再以 `--test` 参数运行内置测试模块（`test.h/c`）：

```bash
make test
```

也可以在构建后直接运行：

```bash
./course_system --test
```

## License

MIT，见 [LICENSE](LICENSE)。


---

## 项目简介

数据结构与算法课程设计作品：用 C 语言实现一个校园选课记录的检索与分析系统。系统围绕选课记录的增删查改与统计分析展开，把课程里学到的多种数据结构真正用在同一个工程里——同一份数据分别用双向链表、AVL 树和哈希表组织，对比不同结构在检索场景下的表现；数据通过 CSV 文件持久化，程序重启后可恢复。

## 功能特点

- **多结构检索**：双向链表（`linked_list`）、AVL 平衡二叉树（`avl_tree`）、哈希表（`hashmap`）三种索引方式并存，统一由 `course_db` 接口层对外提供服务。
- **分层设计**：数据模型（`model`，含随机数据生成）、业务逻辑（`service`）、持久化（`persistence`，CSV 读写）与 CLI 入口（`main.c`）职责分离。
- **数据持久化**：选课记录保存到 `data.csv`，退出后不丢失。
- **外部排序**：附加任务在内存受限环境下用 K 路归并对 10 万条选课记录按学号排序（`external_sort` + `extsort_main.c`）。
- **自带测试**：`test.c` 测试模块验证各数据结构与业务逻辑。
- **一键构建**：`make && ./course_system` 运行主程序，`make extsort && ./extsort` 运行外部排序。

## 技术栈

- C 语言（模块化 `.h` / `.c` 分文件组织）
- 数据结构：双向链表、AVL 树、哈希表、K 路归并外部排序
- Makefile 构建，CSV 文件做数据持久化
