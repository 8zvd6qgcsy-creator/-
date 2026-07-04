/* avl_tree.c — AVL 平衡二叉搜索树实现
 * 以 "学号_课程编号" 为键构建 BST，通过旋转保持平衡
 * 四种旋转：LL(右旋)、RR(左旋)、LR(左右)、RL(右左)
 * 所有基本操作均为 O(log n) */

#include "avl_tree.h"
#include <stdio.h>      /* printf */
#include <stdlib.h>     /* malloc, free, realloc */
#include <string.h>     /* strcmp, strcpy, strstr */

/* 返回两个整数中的较大值 */
static int max(int a, int b) { return a > b ? a : b; }

/* 获取节点高度：空节点高度为 0 */
static int height(AVLNode *n) { return n ? n->height : 0; }

/* 更新节点高度 = 1 + max(左子树高度, 右子树高度) */
static void update_height(AVLNode *n) {
    n->height = 1 + max(height(n->left), height(n->right));
}

/* ---- 四种旋转操作 ---- */

/* LL 型 → 右旋：y 是失衡节点，x 是 y 的左子节点
 *      y          x
 *     / \        / \
 *    x   T3  →  T1  y
 *   / \            / \
 *  T1 T2          T2 T3 */
static AVLNode* rotate_right(AVLNode *y) {
    AVLNode *x  = y->left;       /* x 是 y 的左子节点 */
    AVLNode *T2 = x->right;      /* T2 是 x 的右子树（旋转后成为 y 的左子树） */
    x->right = y;                /* x 的右子节点变为 y */
    y->left  = T2;               /* y 的左子节点变为 T2 */
    update_height(y);            /* 先更新 y 的高度（此时 y 在下方） */
    update_height(x);            /* 再更新 x 的高度（x 在上方） */
    return x;                    /* 返回新的子树根节点 x */
}

/* RR 型 → 左旋：x 是失衡节点，y 是 x 的右子节点
 *    x              y
 *   / \            / \
 *  T1  y    →     x  T3
 *     / \        / \
 *    T2 T3      T1 T2 */
static AVLNode* rotate_left(AVLNode *x) {
    AVLNode *y  = x->right;      /* y 是 x 的右子节点 */
    AVLNode *T2 = y->left;       /* T2 是 y 的左子树（旋转后成为 x 的右子树） */
    y->left  = x;                /* y 的左子节点变为 x */
    x->right = T2;               /* x 的右子节点变为 T2 */
    update_height(x);            /* 先更新 x 的高度 */
    update_height(y);            /* 再更新 y 的高度 */
    return y;                    /* 返回新的子树根节点 y */
}

/* 计算平衡因子：左子树高度 - 右子树高度
 * bf > 1  → 左子树过高
 * bf < -1 → 右子树过高 */
static int get_bf(AVLNode *n) { return height(n->left) - height(n->right); }

/* 平衡操作：检查平衡因子，必要时执行旋转
 * 注意：必须用子节点的平衡因子判定 LL/LR/RR/RL，而非传入的 key。
 * 插入场景下 key 与子节点 key 的关系恰好等价于平衡因子判定；
 * 但删除场景下被删 key 可能位于"另一侧"，用 key 判定会导致错误重平衡 → 树结构损坏。
 * 因此统一采用子节点平衡因子判定，对插入/删除均正确。 */
static AVLNode* balance(AVLNode *node) {
    int bf = get_bf(node);                       /* 计算当前节点的平衡因子 */
    if (bf > 1) {                                /* 左子树过高 */
        if (get_bf(node->left) >= 0)             /* 左子树本身不偏右 → LL 型 */
            return rotate_right(node);           /* 一次右旋即可 */
        else {                                   /* 左子树偏右 → LR 型 */
            node->left = rotate_left(node->left);/* 先左旋左子树 */
            return rotate_right(node);           /* 再右旋当前节点 */
        }
    }
    if (bf < -1) {                               /* 右子树过高 */
        if (get_bf(node->right) <= 0)            /* 右子树本身不偏左 → RR 型 */
            return rotate_left(node);            /* 一次左旋即可 */
        else {                                   /* 右子树偏左 → RL 型 */
            node->right = rotate_right(node->right); /* 先右旋右子树 */
            return rotate_left(node);            /* 再左旋当前节点 */
        }
    }
    return node;                                 /* 未失衡，直接返回 */
}

/* ---- 递归插入 ---- */
static AVLNode* insert_node(AVLNode *node, const char *key,
                             const CourseRecord *rec, int *ok) {
    if (!node) {                                 /* 到达空位置，创建新节点 */
        AVLNode *n = malloc(sizeof(AVLNode));    /* 分配节点内存 */
        if (!n) { *ok = 0; return NULL; }        /* 分配失败 */
        n->data = *rec;                          /* 拷贝记录数据 */
        strncpy(n->key, key, sizeof(n->key) - 1); /* 拷贝键（防溢出） */
        n->key[sizeof(n->key) - 1] = '\0';
        n->left = n->right = NULL;               /* 叶子节点无子节点 */
        n->height = 1;                           /* 叶子高度为 1 */
        *ok = 1;                                 /* 标记插入成功 */
        return n;
    }
    int cmp = strcmp(key, node->key);            /* 比较键值 */
    if (cmp < 0)                                 /* 新键 < 当前键 */
        node->left  = insert_node(node->left,  key, rec, ok);   /* 递归插入左子树 */
    else if (cmp > 0)                            /* 新键 > 当前键 */
        node->right = insert_node(node->right, key, rec, ok);   /* 递归插入右子树 */
    else { *ok = 0; return node; }               /* 键相等 → 重复，不插入 */

    update_height(node);                         /* 回溯时更新节点高度 */
    return balance(node);                        /* 回溯时检查并恢复平衡 */
}

/* ---- 递归删除 ---- */
static AVLNode* delete_node(AVLNode *node, const char *key, int *ok) {
    if (!node) { *ok = 0; return NULL; }         /* 未找到目标，返回 NULL */
    int cmp = strcmp(key, node->key);
    if (cmp < 0) {                               /* 目标在左子树 */
        node->left = delete_node(node->left, key, ok);
    } else if (cmp > 0) {                        /* 目标在右子树 */
        node->right = delete_node(node->right, key, ok);
    } else {                                     /* 找到目标节点 */
        *ok = 1;
        /* 情况1：只有一个子节点或无子节点 */
        if (!node->left || !node->right) {
            AVLNode *tmp = node->left ? node->left : node->right;  /* 取非空子节点 */
            free(node);                          /* 释放当前节点 */
            return tmp;                          /* 返回子节点替代 */
        }
        /* 情况2：有两个子节点 → 用右子树的最小节点替换 */
        AVLNode *succ = node->right;             /* 后继节点从右子树开始 */
        while (succ->left) succ = succ->left;    /* 找到最左（最小）节点 */
        node->data = succ->data;                 /* 拷贝后继节点的数据 */
        strcpy(node->key, succ->key);            /* 拷贝后继节点的键 */
        node->right = delete_node(node->right, succ->key, ok);  /* 递归删除后继节点 */
    }
    if (!node) return NULL;                      /* 节点被删除，返回 NULL */
    update_height(node);                         /* 更新高度 */
    return balance(node);                        /* 回溯恢复平衡（用平衡因子，无需 key） */
}

/* ---- 遍历辅助函数 ---- */

/* 中序遍历收集：按 key 升序遍历所有节点，将记录指针收集到数组中 */
static int inorder_collect(AVLNode *node, CourseRecord ***out, int *idx, int *cap) {
    if (!node) return 1;                              /* 空节点返回成功 */
    if (!inorder_collect(node->left, out, idx, cap)) return 0;  /* 先遍历左子树 */
    if (*idx >= *cap) {                               /* 数组已满则扩容 */
        *cap *= 2;
        CourseRecord **na = realloc(*out, *cap * sizeof(CourseRecord*));
        if (!na) return 0;                            /* 扩容失败 */
        *out = na;
    }
    (*out)[(*idx)++] = &node->data;                   /* 收集当前节点 */
    return inorder_collect(node->right, out, idx, cap); /* 再遍历右子树 */
}

/* 中序遍历搜索：在遍历过程中根据 field 匹配记录
 * field: 0=姓名, 1=课程名称, 2=学院
 * 返回 1=成功，0=内存分配失败 */
static int inorder_search(AVLNode *node, const char *pattern, int field,
                           int fuzzy, CourseRecord ***out, int *count, int *cap) {
    if (!node) return 1;                                /* 空节点返回成功 */
    if (!inorder_search(node->left, pattern, field, fuzzy, out, count, cap)) return 0;
    /* 根据 field 选择要比较的目标字段 */
    const char *target = (field == 0) ? node->data.name :
                         (field == 1) ? node->data.course_name :
                         node->data.college;
    int match = fuzzy ? (strstr(target, pattern) != NULL)      /* 模糊匹配 */
                      : (strcmp(target, pattern) == 0);         /* 精确匹配 */
    if (match) {                                               /* 匹配成功 */
        if (*count >= *cap) {                                  /* 数组不够则扩容 */
            *cap *= 2;
            CourseRecord **na = realloc(*out, *cap * sizeof(CourseRecord*));
            if (!na) return 0;
            *out = na;
        }
        (*out)[(*count)++] = &node->data;                      /* 保存记录指针 */
    }
    return inorder_search(node->right, pattern, field, fuzzy, out, count, cap); /* 右子树 */
}

/* ---- 公开接口实现 ---- */

/* 创建空 AVL 树 */
AVLTree* avl_create(void) {
    AVLTree *t = malloc(sizeof(AVLTree));  /* 分配树结构体 */
    if (!t) return NULL;                     /* 分配失败 */
    t->root = NULL;                         /* 根节点为空 */
    t->size = 0;                            /* 大小为 0 */
    return t;
}

/* 插入记录：构造键，调用递归插入 */
int avl_insert(AVLTree *tree, const CourseRecord *rec) {
    if (!tree || !rec) return 0;             /* 参数校验 */
    char key[22];
    make_key(rec->student_id, rec->course_id, key, 22);  /* 构造复合键 */
    int ok = 0;
    tree->root = insert_node(tree->root, key, rec, &ok);  /* 递归插入 */
    if (ok) tree->size++;                                  /* 插入成功则 size+1 */
    return ok;
}

/* 删除记录 */
int avl_delete(AVLTree *tree, const char *sid, const char *cid) {
    if (!tree || !sid || !cid) return 0;    /* 参数校验 */
    char key[22];
    make_key(sid, cid, key, 22);
    int ok = 0;
    tree->root = delete_node(tree->root, key, &ok);       /* 递归删除 */
    if (ok) tree->size--;
    return ok;
}

/* 精确查找：利用 BST 特性二分查找 O(log n) */
AVLNode* avl_find_by_id(AVLTree *tree, const char *sid, const char *cid) {
    if (!tree || !sid || !cid) return NULL; /* 参数校验 */
    char key[22];
    make_key(sid, cid, key, 22);
    AVLNode *cur = tree->root;                /* 从根节点开始 */
    while (cur) {
        int cmp = strcmp(key, cur->key);      /* 比较键值 */
        if (cmp == 0) return cur;             /* 找到 */
        cur = (cmp < 0) ? cur->left : cur->right;  /* 小了走左边，大了走右边 */
    }
    return NULL;                              /* 未找到 */
}

/* 按姓名查找：中序遍历整棵树匹配 */
int avl_find_by_name(AVLTree *tree, const char *name, int fuzzy,
                     CourseRecord ***out, int *out_count) {
    if (out_count) *out_count = 0;
    if (out) *out = NULL;
    if (!tree || !name || !out || !out_count) return 0;
    int cap = tree->size > 0 ? tree->size : 16;    /* 初始容量 */
    *out = malloc(cap * sizeof(CourseRecord*));     /* 分配结果数组 */
    if (!*out) return 0;
    inorder_search(tree->root, name, 0, fuzzy, out, out_count, &cap);  /* field=0 姓名 */
    return *out_count;
}

/* 按课程名称查找：中序遍历匹配 */
int avl_find_by_course(AVLTree *tree, const char *course, int fuzzy,
                       CourseRecord ***out, int *out_count) {
    if (out_count) *out_count = 0;
    if (out) *out = NULL;
    if (!tree || !course || !out || !out_count) return 0;
    int cap = tree->size > 0 ? tree->size : 16;
    *out = malloc(cap * sizeof(CourseRecord*));
    if (!*out) return 0;
    inorder_search(tree->root, course, 1, fuzzy, out, out_count, &cap);  /* field=1 课程名 */
    return *out_count;
}

/* 按学院查找：中序遍历匹配 */
int avl_find_by_college(AVLTree *tree, const char *college,
                        CourseRecord ***out, int *out_count) {
    if (out_count) *out_count = 0;
    if (out) *out = NULL;
    if (!tree || !college || !out || !out_count) return 0;
    int cap = tree->size > 0 ? tree->size : 16;
    *out = malloc(cap * sizeof(CourseRecord*));
    if (!*out) return 0;
    inorder_search(tree->root, college, 2, 0, out, out_count, &cap);  /* field=2 学院，精确匹配 */
    return *out_count;
}

/* 修改成绩 */
int avl_update(AVLTree *tree, const char *sid, const char *cid, int score) {
    AVLNode *n = avl_find_by_id(tree, sid, cid);   /* 精确查找 */
    if (n) { n->data.score = score; return 1; }    /* 修改成功 */
    return 0;                                       /* 未找到 */
}

/* 中序遍历收集全部记录（返回按 key 升序排列的指针数组） */
int avl_traverse(AVLTree *tree, CourseRecord ***out, int *out_count) {
    if (out_count) *out_count = 0;
    if (out) *out = NULL;
    if (!tree || !out || !out_count) return 0;
    if (tree->size == 0) return 0;
    int cap = tree->size;
    *out = malloc(cap * sizeof(CourseRecord*));
    if (!*out) return 0;
    int idx = 0;
    inorder_collect(tree->root, out, &idx, &cap);  /* 中序遍历收集 */
    *out_count = idx;
    return idx;
}

/* 递归释放所有节点的内存 */
static void free_nodes(AVLNode *n) {
    if (!n) return;                    /* 空节点直接返回 */
    free_nodes(n->left);               /* 先释放左子树 */
    free_nodes(n->right);              /* 再释放右子树 */
    free(n);                           /* 最后释放当前节点（后序遍历） */
}

/* 销毁 AVL 树 */
void avl_destroy(AVLTree *tree) {
    if (!tree) return;                 /* NULL 防护 */
    free_nodes(tree->root);            /* 递归释放所有节点 */
    free(tree);                        /* 释放树结构体 */
}
