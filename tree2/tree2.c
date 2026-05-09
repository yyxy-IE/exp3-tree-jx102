/**
 * 实验：目录树查看器（仿 Linux tree 命令）
 * 学号：__________  姓名：__________
 * 说明：请补全所有标记为 TODO 的函数体，不要修改其他代码。
 * 目录树查看器（仿 Linux tree 命令）
 * 完整实现版本（C语言，左孩子右兄弟二叉树）
 * 编译：gcc -o tree tree.c -std=c99
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>

// ================== 二叉树结点定义 ==================
typedef struct FileNode {
    char *name;                  // 文件/目录名
    int isDir;                   // 1:目录 0:文件
    struct FileNode *firstChild; // 左孩子：第一个子项
    struct FileNode *nextSibling;// 右兄弟：下一个同层项
} FileNode;

// ================== 函数声明 ==================
FileNode* createNode(const char *name, int isDir);
int cmpNode(const void *a, const void *b);
FileNode* buildTree(const char *path);
void printTree(FileNode *node, const char *prefix, int isLast);
int countNodes(FileNode *root);
int countLeaves(FileNode *root);
int treeHeight(FileNode *root);
void countDirFile(FileNode *root, int *dirs, int *files);
void freeTree(FileNode *root);
char* getBaseName(void);

// ================== 需要补全的函数 ==================

// 创建新结点（分配内存、复制字符串、初始化指针）
FileNode* createNode(const char *name, int isDir) {
    // TODO: 实现
    FileNode* node = (FileNode*)malloc(sizeof(FileNode));
    if (node == NULL) {
        perror("malloc failed");
        return NULL;
    }
    node->name = strdup(name);
    if (node->name == NULL) {
        perror("strdup failed");
        free(node);
        return NULL;
    }
    node->isDir = isDir;
    node->firstChild = NULL;
    node->nextSibling = NULL;
    return node;
}

// 比较函数，用于 qsort 对子项按名称排序
int cmpNode(const void *a, const void *b) {
    // TODO: 实现
    FileNode* nodeA = *((FileNode**)a);
    FileNode* nodeB = *((FileNode**)b);
    // 目录优先于文件
    if (nodeA->isDir != nodeB->isDir) {
        return nodeB->isDir - nodeA->isDir; // 目录在前
    }
    // 然后按名称升序排列
    return strcasecmp(nodeA->name, nodeB->name);
}

// 递归构建目录树（核心难点）
FileNode* buildTree(const char *path) {
    // TODO: 实现
    // 步骤提示：
    // 1. opendir 打开目录，失败返回 NULL
    DIR *dir = opendir(path);
    if (dir == NULL) {
        perror("opendir failed");
        return NULL;
    }
    // 2. 从 path 中提取最后的目录名作为当前结点名（注意处理根目录"/"）
    const char *lastSlash = strrchr(path, '/');
    const char *dirname = path;
    if (lastSlash != NULL) {
        if (*(lastSlash + 1) != '\0') {
            dirname = lastSlash + 1;
        } else {
            // 处理以'/'结尾的情况
            const char *secondLast = lastSlash;
            while (secondLast > path && *secondLast != '/') {
                secondLast--;
            }
            if (secondLast != lastSlash) {
                dirname = secondLast + 1;
            }
        }
    }
    // 3. 创建当前目录结点
    FileNode *currentDir = createNode(dirname, 1);
    if (currentDir == NULL) {
        closedir(dir);
        return NULL;
    }
    // 4. 循环 readdir，跳过 "." 和 ".."
    struct dirent *entry;
    FileNode **children = NULL;
    int childCount = 0;
    int capacity = 0;
    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        // 5. 拼接完整路径，用 stat 判断类型
        char fullPath[4096];
        snprintf(fullPath, sizeof(fullPath), "%s/%s", path, entry->d_name);
        struct stat st;
        if (stat(fullPath, &st) != 0) {
            continue; // 跳过无法访问的文件
        }
        int isDir = S_ISDIR(st.st_mode) ? 1 : 0;
        FileNode *childNode = NULL;
        // 6. 若是目录，递归调用 buildTree；若是普通文件，调用 createNode
        if (isDir) {
            childNode = buildTree(fullPath);
        } else {
            childNode = createNode(entry->d_name, 0);
        }
        if (childNode == NULL) {
            continue;
        }
        // 7. 将得到的子结点存入临时数组
        if (childCount >= capacity) {
            capacity = capacity == 0 ? 16 : capacity * 2;
            FileNode **newChildren = (FileNode**)realloc(children, capacity * sizeof(FileNode*));
            if (newChildren == NULL) {
                perror("realloc failed");
                free(childNode);
                continue;
            }
            children = newChildren;
        }
        children[childCount++] = childNode;
    }
    // 8. 关闭目录
    closedir(dir);
    // 9. 对子结点数组排序（调用 qsort 和 cmpNode）
    if (childCount > 1) {
        qsort(children, childCount, sizeof(FileNode*), cmpNode);
    }
    // 10. 将排序后的子结点链接成兄弟链表（firstChild 指向第一个，后续 nextSibling）
    if (childCount > 0) {
        currentDir->firstChild = children[0];
        for (int i = 0; i < childCount - 1; i++) {
            children[i]->nextSibling = children[i + 1];
        }
        children[childCount - 1]->nextSibling = NULL;
    }
    // 11. 释放临时数组，返回当前目录结点
    free(children);
    return currentDir;
}

// 树形输出（仿 tree 命令）
void printTree(FileNode *node, const char *prefix, int isLast) {
    // TODO: 实现
    // 步骤提示：
    // 1. 如果 node 为空，返回
    if (node == NULL) {
        return;
    }
    // 2. 输出前缀、分支符号（isLast ? "`-- " : "|-- "）、结点名
    printf("%s%s%s", prefix, isLast ? "`-- " : "|-- ", node->name);
    // 3. 如果是目录，输出 "/"
    if (node->isDir) {
        printf("/");
    }
    // 4. 换行
    printf("\n");
    // 5. 如果没有孩子，返回
    if (node->firstChild == NULL) {
        return;
    }
    // 6. 遍历孩子链表，对每个孩子：
    FileNode *child = node->firstChild;
    int count = 0;
    FileNode *tmp = child;
    while (tmp) { count++; tmp = tmp->nextSibling; }
    int index = 0;
    while (child) {
        index++;
        int childIsLast = (index == count) ? 1 : 0;
        char *newPrefix = (char*)malloc(strlen(prefix) + 5);
        if (newPrefix == NULL) {
            perror("malloc failed");
            return;
        }
        sprintf(newPrefix, "%s%s", prefix, isLast ? "    " : "|   ");
        // 计算新前缀 = prefix + (isLast ? "    " : "|   ")
        // 判断是否为最后一个孩子
        // 递归调用 printTree
        printTree(child, newPrefix, childIsLast);
        free(newPrefix);
        child = child->nextSibling;
    }
}

// 统计二叉树结点总数
int countNodes(FileNode *root) {
    // TODO: 实现（递归）
    if (root == NULL) {
        return 0;
    }
    int count = 1; // 当前节点
    count += countNodes(root->firstChild); // 左孩子
    count += countNodes(root->nextSibling); // 右兄弟
    return count;
}

// 统计叶子结点数（firstChild == NULL 的结点）
int countLeaves(FileNode *root) {
    // TODO: 实现（递归）
    if (root == NULL) {
        return 0;
    }
    if (root->firstChild == NULL) {
        // 没有子节点，是叶子节点
        return 1 + countLeaves(root->nextSibling);
    } else {
        // 有子节点，不是叶子节点
        return countLeaves(root->firstChild) + countLeaves(root->nextSibling);
    }
}

// 计算二叉树高度（根深度为1，空树高度为0）
int treeHeight(FileNode *root) {
    // TODO: 实现（递归）
    if (root == NULL) {
        return 0;
    }
    int maxChildHeight = 0;
    FileNode *child = root->firstChild;
    while (child) {
        int childHeight = treeHeight(child);
        if (childHeight > maxChildHeight) {
            maxChildHeight = childHeight;
        }
        child = child->nextSibling;
    }
    return 1 + maxChildHeight;
}

// 统计目录数和文件数（遍历整棵树）
void countDirFile(FileNode *root, int *dirs, int *files) {
    // TODO: 实现（递归）
    if (root == NULL) {
        return;
    }
    if (root->isDir) {
        (*dirs)++;
    } else {
        (*files)++;
    }
    countDirFile(root->firstChild, dirs, files);
    countDirFile(root->nextSibling, dirs, files);
}

// 释放整棵树的内存
void freeTree(FileNode *root) {
    // TODO: 实现（递归释放左右子树，最后释放当前结点）
    if (root == NULL) {
        return;
    }
    freeTree(root->firstChild);
    freeTree(root->nextSibling);
    free(root->name);
    free(root);
}

// 获取当前工作目录的“基本名称”（用于显示根结点名）
char* getBaseName(void) {
    // TODO: 实现
    // 提示：调用 getcwd(NULL,0) 获取绝对路径，提取最后一个 '/' 之后的部分
    // 注意释放 getcwd 分配的内存
    char *cwd = getcwd(NULL, 0);
    if (cwd == NULL) {
        perror("getcwd failed");
        return NULL;
    }
    char *lastSlash = strrchr(cwd, '/');
    char *result = NULL;
    if (lastSlash != NULL) {
        if (*(lastSlash + 1) != '\0') {
            result = strdup(lastSlash + 1);
        } else {
            char *temp = cwd;
            while (temp < lastSlash && *temp != '\0') {
                temp++;
            }
            if (temp != lastSlash) {
                result = strdup(temp);
            } else {
                result = strdup(cwd);
            }
        }
    } else {
        result = strdup(cwd);
    }
    free(cwd);
    if (result == NULL) {
        perror("strdup failed");
    }
    return result;
}

int main(int argc, char *argv[]) {
    char targetPath[1024];
    if (argc >= 2) {
        strncpy(targetPath, argv[1], sizeof(targetPath)-1);
        targetPath[sizeof(targetPath)-1] = '\0';
    } else {
        if (getcwd(targetPath, sizeof(targetPath)) == NULL) {
            perror("getcwd");
            return 1;
        }
    }

    int len = strlen(targetPath);
    if (len > 0 && targetPath[len-1] == '/')
        targetPath[len-1] = '\0';

    struct stat st;
    if (stat(targetPath, &st) != 0) {
        perror("stat");
        return 1;
    }
    if (!S_ISDIR(st.st_mode)) {
        fprintf(stderr, "错误: %s 不是目录\n", targetPath);
        return 1;
    }

    FileNode *root = buildTree(targetPath);
    if (!root) {
        fprintf(stderr, "无法构建目录树\n");
        return 1;
    }

    // 输出根目录名
    char *displayName = NULL;
    if (argc >= 2) {
        displayName = root->name;
    } else {
        displayName = getBaseName();
    }
    printf("%s/\n", displayName);
    if (argc < 2) free(displayName);

    FileNode *child = root->firstChild;
    int childCount = 0;
    FileNode *tmp = child;
    while (tmp) { childCount++; tmp = tmp->nextSibling; }
    int idx = 0;
    while (child) {
        int isLast = (++idx == childCount);
        printTree(child, "", isLast);
        child = child->nextSibling;
    }

    int dirs = 0, files = 0;
    countDirFile(root, &dirs, &files);
    printf("\n%d 个目录, %d 个文件\n", dirs, files);
    printf("二叉树结点总数: %d\n", countNodes(root));
    printf("叶子结点数: %d\n", countLeaves(root));
    printf("树的高度: %d\n", treeHeight(root));

    freeTree(root);
    return 0;
}