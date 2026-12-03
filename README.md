# 校园选课记录检索与大数据分析系统

<p>
  <a href="https://github.com/8zvd6qgcsy-creator/-/actions/workflows/ci.yml"><img alt="CI" src="https://github.com/8zvd6qgcsy-creator/-/actions/workflows/ci.yml/badge.svg"></a>
  <img alt="C99" src="https://img.shields.io/badge/C-C99-00599C">
  <img alt="Dependencies: None" src="https://img.shields.io/badge/Dependencies-None-4fb67a">
</p>

数据结构与算法课程设计 — 纯 C99 实现，无第三方依赖。

## ✨ 核心功能

- **多数据结构索引**：自主实现双向链表（`linked_list`）、AVL 平衡二叉树（`avl_tree`）与链地址哈希表（`hashmap`）
- **统一数据库接口**：`course_db` 封装多索引同步增删改查与性能对比
- **CSV 持久化**：`persistence` 支持选课记录导入与导出
- **K 路归并外部排序（附加任务 2）**：在内存受限（1000 条/次）条件下完成 10 万条记录按学号外部排序（`K = 10` 路归并，600,000 次记录级读写）

## 📁 项目结构

```text
.
├── main.c              # 主程序 CLI 入口（任务 1-6）
├── extsort_main.c      # 附加任务 2 CLI 入口（外部排序）
├── external_sort.h/c   # 附加任务 2：K 路归并外部排序
├── model.h/c           # 数据模型 & 随机数据生成
├── linked_list.h/c     # 双向链表实现
├── avl_tree.h/c        # AVL 树实现
├── hashmap.h/c         # 哈希表实现
├── course_db.h/c       # 统一接口层
├── persistence.h/c     # 数据持久化（CSV）
├── service.h/c         # 业务逻辑层
├── test.h/c            # 自动化功能与单元测试模块
├── Makefile            # 构建与测试脚本
├── .github/workflows/ci.yml  # Ubuntu / macOS 自动编译与测试
└── CHANGELOG.md
```

## 🔨 编译与运行

```bash
# 编译并运行主程序（任务 1-6）
make && ./course_system

# 编译并运行外部排序（附加任务 2）
make extsort && ./extsort
```

## 🧪 运行测试

```bash
# 运行内置功能测试（./course_system --test）
make test
```

## 🧹 清理构建产物

```bash
make clean
make extsort-clean
```

## 🛠 开发环境

- 语言：C99（`-std=c99 -O2 -Wall -Wextra`）
- 编译器：GCC / Clang / MinGW-w64
- 依赖：无第三方依赖，所有数据结构自主实现
