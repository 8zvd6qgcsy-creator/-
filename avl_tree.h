/* avl_tree.h — AVL 平衡二叉搜索树
 * 自平衡二叉搜索树，以复合主键 "学号_课程编号" 作为键值
 * 高度差不超过 1，确保查找、插入、删除均为 O(log n) */

#ifndef AVL_TREE_H
#define AVL_TREE_H

#include "model.h"

/* AVL 树节点：包含选课记录、键、左右子节点和高度 */
typedef struct AVLNode {
    CourseRecord data;          /* 存储的选课记录 */
    char key[22];               /* 排序键："学号_课程编号" */
    struct AVLNode *left;       /* 左子节点指针 */
    struct AVLNode *right;      /* 右子节点指针 */
    int height;                 /* 节点高度（叶子高度为 1） */
} AVLNode;

/* AVL 树结构体 */
typedef struct {
    AVLNode *root;              /* 根节点指针，空树为 NULL */
    int size;                   /* 节点总数 */
} AVLTree;

/* 创建一棵空的 AVL 树 */
AVLTree* avl_create(void);

/* 插入选课记录，主键重复返回 0，否则返回 1 */
int      avl_insert(AVLTree *tree, const CourseRecord *rec);

/* 根据学号和课程编号删除节点 */
int      avl_delete(AVLTree *tree, const char *sid, const char *cid);

/* 根据学号和课程编号二分查找，返回节点指针 */
AVLNode* avl_find_by_id(AVLTree *tree, const char *sid, const char *cid);

/* 中序遍历查找姓名，fuzzy=1 模糊匹配 */
int      avl_find_by_name(AVLTree *tree, const char *name, int fuzzy,
                          CourseRecord ***out, int *out_count);

/* 中序遍历查找课程名称，fuzzy=1 模糊匹配 */
int      avl_find_by_course(AVLTree *tree, const char *course, int fuzzy,
                            CourseRecord ***out, int *out_count);

/* 中序遍历查找学院 */
int      avl_find_by_college(AVLTree *tree, const char *college,
                             CourseRecord ***out, int *out_count);

/* 修改指定记录的成绩 */
int      avl_update(AVLTree *tree, const char *sid, const char *cid, int score);

/* 中序遍历，按 key 升序收集所有记录指针 */
int      avl_traverse(AVLTree *tree, CourseRecord ***out, int *out_count);

/* 递归销毁所有节点并释放树结构 */
void     avl_destroy(AVLTree *tree);

#endif  /* AVL_TREE_H */
