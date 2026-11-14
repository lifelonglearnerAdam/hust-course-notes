#include <iostream>
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace std;

#define OK 1
#define ERROR 0
#define TRUE 1
#define FALSE 0

typedef int status;
typedef int KeyType;

/*
    二叉树结点数据类型
    key 是关键字
    others 是其他信息
*/
typedef struct {
    KeyType key;
    char others[20];
} TElemType;

/*
    二叉树结点定义
*/
typedef struct BiTNode {
    TElemType data;
    struct BiTNode *lchild, *rchild;
} BiTNode, *BiTree;

/*======================
  创建二叉树时使用的全局变量
======================*/
int idx = 0;

/*======================
  多二叉树管理结构
======================*/
const int MAX_TREE_NUM = 50;

typedef struct {
    char name[50];
    BiTree T;
    int used;
} TreeItem;

typedef struct {
    TreeItem elem[MAX_TREE_NUM];
    int length;
} TreeManager;

/*======================
  工具函数
======================*/

/*
    字符串复制函数
*/
void CopyString(char a[], const char b[]) {
    strcpy(a, b);
}

/*
    输出一个结点的数据
*/
void PrintElem(TElemType e) {
    cout << "(" << e.key << "," << e.others << ")";
}

/*
    遍历时访问结点的函数
*/
void Visit(BiTree T) {
    if (T) {
        cout << T->data.key << "," << T->data.others << " ";
    }
}

/*
    复制一棵二叉树
*/
BiTree CloneTree(BiTree T) {
    if (!T) return NULL;

    BiTree p = (BiTree)malloc(sizeof(BiTNode));
    p->data = T->data;
    p->lchild = CloneTree(T->lchild);
    p->rchild = CloneTree(T->rchild);

    return p;
}

/*======================
  基本功能函数
======================*/

/*
    按先序序列创建二叉树
    key 为 0 或 -1 表示空结点
*/
void preBuildTree(BiTree &T, TElemType definition[]) {
    TElemType elem = definition[idx++];

    if (elem.key == 0 || elem.key == -1) {
        T = NULL;
        return;
    }

    T = (BiTNode*)malloc(sizeof(BiTNode));
    T->data = elem;
    T->lchild = NULL;
    T->rchild = NULL;

    preBuildTree(T->lchild, definition);
    preBuildTree(T->rchild, definition);
}

/*
    检查二叉树中关键字是否唯一
*/
int checkUnique(BiTree T, int keyArray[], int *count) {
    if (T == NULL) return 1;

    for (int i = 0; i < *count; i++) {
        if (keyArray[i] == T->data.key) return 0;
    }

    keyArray[*count] = T->data.key;
    (*count)++;

    if (!checkUnique(T->lchild, keyArray, count)) return 0;
    if (!checkUnique(T->rchild, keyArray, count)) return 0;

    return 1;
}

/*
    创建二叉树
*/
status CreateBiTree(BiTree &T, TElemType definition[]) {
    idx = 0;
    preBuildTree(T, definition);

    int keyArray[1000];
    int count = 0;

    if (!checkUnique(T, keyArray, &count)) return ERROR;

    return OK;
}

/*
    销毁二叉树
*/
status DestroyBiTree(BiTree &T) {
    if (T == NULL) return OK;

    DestroyBiTree(T->lchild);
    DestroyBiTree(T->rchild);

    free(T);
    T = NULL;

    return OK;
}

/*
    清空二叉树
*/
status ClearBiTree(BiTree &T) {
    return DestroyBiTree(T);
}

/*
    判断二叉树是否为空
*/
status BiTreeEmpty(BiTree T) {
    return T == NULL ? TRUE : FALSE;
}

/*
    求二叉树深度
*/
int BiTreeDepth(BiTree T) {
    if (T == NULL) return 0;

    int l = BiTreeDepth(T->lchild);
    int r = BiTreeDepth(T->rchild);

    return (l > r ? l : r) + 1;
}

/*
    根据关键字查找结点
*/
BiTNode* LocateNode(BiTree T, KeyType e) {
    if (T == NULL) return NULL;

    if (T->data.key == e) return T;

    BiTNode *left = LocateNode(T->lchild, e);
    if (left) return left;

    return LocateNode(T->rchild, e);
}

/*
    判断关键字是否存在，但排除某个结点
*/
int KeyExistsExclude(BiTree T, KeyType key, BiTNode *exclude) {
    if (T == NULL) return 0;

    if (T != exclude && T->data.key == key) return 1;

    return KeyExistsExclude(T->lchild, key, exclude) ||
           KeyExistsExclude(T->rchild, key, exclude);
}

/*
    判断关键字是否存在
*/
int KeyExists(BiTree T, KeyType key) {
    if (T == NULL) return 0;

    if (T->data.key == key) return 1;

    return KeyExists(T->lchild, key) || KeyExists(T->rchild, key);
}

/*
    给指定结点赋值
*/
status Assign(BiTree &T, KeyType e, TElemType value) {
    BiTNode *target = LocateNode(T, e);

    if (target == NULL) return ERROR;

    if (value.key != target->data.key) {
        if (KeyExistsExclude(T, value.key, target)) return ERROR;
    }

    target->data = value;

    return OK;
}

/*
    查找某个结点的双亲结点
*/
BiTNode* FindParent(BiTree T, KeyType e) {
    if (T == NULL) return NULL;

    if ((T->lchild && T->lchild->data.key == e) ||
        (T->rchild && T->rchild->data.key == e))
        return T;

    BiTNode *left = FindParent(T->lchild, e);
    if (left) return left;

    return FindParent(T->rchild, e);
}

/*
    获取某个结点的兄弟结点
*/
BiTNode* GetSibling(BiTree T, KeyType e) {
    if (T == NULL || T->data.key == e) return NULL;

    BiTNode *parent = FindParent(T, e);

    if (parent == NULL) return NULL;

    if (parent->lchild && parent->lchild->data.key == e)
        return parent->rchild;
    else
        return parent->lchild;
}

/*
    插入结点

    LR = -1：作为新的根结点插入，原树作为新根的右子树
    LR = 0 ：插入到指定结点的左子树位置
    LR = 1 ：插入到指定结点的右子树位置
*/
status InsertNode(BiTree &T, KeyType e, int LR, TElemType c) {
    if (KeyExists(T, c.key)) return ERROR;

    BiTNode *newNode = (BiTNode*)malloc(sizeof(BiTNode));
    newNode->data = c;
    newNode->lchild = NULL;
    newNode->rchild = NULL;

    if (LR == -1) {
        newNode->rchild = T;
        T = newNode;
        return OK;
    }

    BiTNode *target = LocateNode(T, e);

    if (target == NULL) {
        free(newNode);
        return ERROR;
    }

    if (LR == 0) {
        newNode->rchild = target->lchild;
        target->lchild = newNode;
    } else if (LR == 1) {
        newNode->rchild = target->rchild;
        target->rchild = newNode;
    } else {
        free(newNode);
        return ERROR;
    }

    return OK;
}

/*
    查找结点及其双亲结点
*/
void FindNode(BiTree T, KeyType e, BiTree &p, BiTree &parent) {
    if (!T) return;

    if (T->data.key == e) {
        p = T;
        return;
    }

    parent = T;
    FindNode(T->lchild, e, p, parent);
    if (p) return;

    parent = T;
    FindNode(T->rchild, e, p, parent);
}

/*
    删除结点
*/
status DeleteNode(BiTree &T, KeyType e) {
    BiTree p = NULL;
    BiTree parent = NULL;

    FindNode(T, e, p, parent);

    if (!p) return ERROR;

    if (!p->lchild && !p->rchild) {
        if (!parent) T = NULL;
        else if (parent->lchild == p) parent->lchild = NULL;
        else parent->rchild = NULL;

        free(p);
    } else if (!p->rchild) {
        if (!parent) T = p->lchild;
        else if (parent->lchild == p) parent->lchild = p->lchild;
        else parent->rchild = p->lchild;

        free(p);
    } else if (!p->lchild) {
        if (!parent) T = p->rchild;
        else if (parent->lchild == p) parent->lchild = p->rchild;
        else parent->rchild = p->rchild;

        free(p);
    } else {
        BiTree LC = p->lchild;
        BiTree RC = p->rchild;

        if (!parent) T = LC;
        else if (parent->lchild == p) parent->lchild = LC;
        else parent->rchild = LC;

        BiTree temp = LC;

        while (temp->rchild) {
            temp = temp->rchild;
        }

        temp->rchild = RC;

        free(p);
    }

    return OK;
}

/*
    先序遍历
*/
status PreOrderTraverse(BiTree T, void (*visit)(BiTree)) {
    if (T) {
        visit(T);
        PreOrderTraverse(T->lchild, visit);
        PreOrderTraverse(T->rchild, visit);
    }

    return OK;
}

/*
    中序遍历
*/
status InOrderTraverse(BiTree T, void (*visit)(BiTree)) {
    if (T) {
        InOrderTraverse(T->lchild, visit);
        visit(T);
        InOrderTraverse(T->rchild, visit);
    }

    return OK;
}

/*
    后序遍历，使用非递归方式
*/
status PostOrderTraverse(BiTree T, void (*visit)(BiTree)) {
    BiTree stack[1000];
    int top = 0;

    BiTree p = T;
    BiTree prev = NULL;

    while (p || top > 0) {
        while (p) {
            stack[top++] = p;
            p = p->lchild;
        }

        p = stack[top - 1];

        if (!p->rchild || p->rchild == prev) {
            visit(p);
            prev = p;
            top--;
            p = NULL;
        } else {
            p = p->rchild;
        }
    }

    return OK;
}

/*
    层序遍历
*/
status LevelOrderTraverse(BiTree T, void (*visit)(BiTree)) {
    if (!T) return OK;

    BiTree queue[1000];
    int front = 0;
    int rear = 0;

    queue[rear++] = T;

    while (front < rear) {
        BiTree p = queue[front++];

        visit(p);

        if (p->lchild) queue[rear++] = p->lchild;
        if (p->rchild) queue[rear++] = p->rchild;
    }

    return OK;
}

/*======================
  附加功能 1：求最大路径和
  这里求的是从根结点到叶子结点的最大路径和
======================*/
int MaxPathSum(BiTree T) {
    if (T == NULL) return -1000000000;

    if (T->lchild == NULL && T->rchild == NULL)
        return T->data.key;

    int left = MaxPathSum(T->lchild);
    int right = MaxPathSum(T->rchild);

    return T->data.key + (left > right ? left : right);
}

/*======================
  附加功能 2：求最近公共祖先
======================*/
BiTree LowestCommonAncestor(BiTree T, KeyType e1, KeyType e2) {
    if (T == NULL) return NULL;

    if (T->data.key == e1 || T->data.key == e2)
        return T;

    BiTree left = LowestCommonAncestor(T->lchild, e1, e2);
    BiTree right = LowestCommonAncestor(T->rchild, e1, e2);

    if (left && right) return T;

    return left ? left : right;
}

/*
    判断结点是否存在
*/
int Exists(BiTree T, KeyType e) {
    return LocateNode(T, e) != NULL;
}

/*======================
  附加功能 3：翻转二叉树
======================*/
void InvertTree(BiTree &T) {
    if (T == NULL) return;

    BiTree temp = T->lchild;
    T->lchild = T->rchild;
    T->rchild = temp;

    InvertTree(T->lchild);
    InvertTree(T->rchild);
}

/*======================
  附加功能 4：二叉树文件保存与加载
======================*/

/*
    按照先序方式保存结点
    pos 表示结点在完全二叉树中的位置编号
    根结点为 1
    左孩子为 2 * pos
    右孩子为 2 * pos + 1
*/
void SavePre(BiTree T, FILE *fp, int pos) {
    if (!T) return;

    fprintf(fp, "%d %d %s\n", pos, T->data.key, T->data.others);

    SavePre(T->lchild, fp, 2 * pos);
    SavePre(T->rchild, fp, 2 * pos + 1);
}

/*
    保存二叉树到文件
*/
status SaveBiTree(BiTree T, char FileName[]) {
    FILE *fp = fopen(FileName, "w");

    if (!fp) return ERROR;

    SavePre(T, fp, 1);

    fclose(fp);

    return OK;
}

/*
    根据位置编号插入结点
*/
void InsertByPos(BiTree &T, int pos, int key, char others[]) {
    if (T == NULL) {
        T = (BiTree)malloc(sizeof(BiTNode));
        T->data.key = 0;
        strcpy(T->data.others, "");
        T->lchild = NULL;
        T->rchild = NULL;
    }

    if (pos == 1) {
        T->data.key = key;
        strcpy(T->data.others, others);
        return;
    }

    int path[100];
    int top = 0;
    int temp = pos;

    while (temp > 1) {
        path[top++] = temp % 2;
        temp /= 2;
    }

    BiTree p = T;

    for (int i = top - 1; i > 0; i--) {
        if (path[i] == 0) {
            if (!p->lchild) {
                p->lchild = (BiTree)malloc(sizeof(BiTNode));
                p->lchild->data.key = 0;
                strcpy(p->lchild->data.others, "");
                p->lchild->lchild = NULL;
                p->lchild->rchild = NULL;
            }

            p = p->lchild;
        } else {
            if (!p->rchild) {
                p->rchild = (BiTree)malloc(sizeof(BiTNode));
                p->rchild->data.key = 0;
                strcpy(p->rchild->data.others, "");
                p->rchild->lchild = NULL;
                p->rchild->rchild = NULL;
            }

            p = p->rchild;
        }
    }

    if (path[0] == 0) {
        if (!p->lchild) {
            p->lchild = (BiTree)malloc(sizeof(BiTNode));
            p->lchild->data.key = 0;
            strcpy(p->lchild->data.others, "");
            p->lchild->lchild = NULL;
            p->lchild->rchild = NULL;
        }

        p = p->lchild;
    } else {
        if (!p->rchild) {
            p->rchild = (BiTree)malloc(sizeof(BiTNode));
            p->rchild->data.key = 0;
            strcpy(p->rchild->data.others, "");
            p->rchild->lchild = NULL;
            p->rchild->rchild = NULL;
        }

        p = p->rchild;
    }

    p->data.key = key;
    strcpy(p->data.others, others);
}

/*
    从文件加载二叉树
*/
status LoadBiTree(BiTree &T, char FileName[]) {
    FILE *fp = fopen(FileName, "r");

    if (!fp) return ERROR;

    ClearBiTree(T);
    T = NULL;

    int pos;
    int key;
    char others[20];

    while (fscanf(fp, "%d %d %s", &pos, &key, others) == 3) {
        InsertByPos(T, pos, key, others);
    }

    fclose(fp);

    return OK;
}

/*======================
  附加功能 5：多二叉树管理
======================*/

/*
    初始化多二叉树管理器
*/
void InitManager(TreeManager &M) {
    M.length = 0;

    for (int i = 0; i < MAX_TREE_NUM; i++) {
        M.elem[i].used = 0;
        M.elem[i].T = NULL;
        strcpy(M.elem[i].name, "");
    }
}

/*
    根据名称查找二叉树
    找到返回下标
    未找到返回 -1
*/
int FindTreeIndex(TreeManager M, const char name[]) {
    for (int i = 0; i < MAX_TREE_NUM; i++) {
        if (M.elem[i].used && strcmp(M.elem[i].name, name) == 0)
            return i;
    }

    return -1;
}

/*
    将当前二叉树加入多树管理器
*/
status AddTree(TreeManager &M, const char name[], BiTree T) {
    if (FindTreeIndex(M, name) != -1) return ERROR;

    for (int i = 0; i < MAX_TREE_NUM; i++) {
        if (!M.elem[i].used) {
            M.elem[i].used = 1;
            strcpy(M.elem[i].name, name);
            M.elem[i].T = CloneTree(T);
            M.length++;
            return OK;
        }
    }

    return ERROR;
}

/*
    从多树管理器中删除某棵二叉树
*/
status RemoveTree(TreeManager &M, const char name[]) {
    int pos = FindTreeIndex(M, name);

    if (pos == -1) return ERROR;

    DestroyBiTree(M.elem[pos].T);

    M.elem[pos].used = 0;
    strcpy(M.elem[pos].name, "");
    M.length--;

    return OK;
}

/*
    显示当前管理的所有二叉树
*/
void ListTrees(TreeManager M) {
    cout << "当前管理的二叉树如下：" << endl;

    for (int i = 0; i < MAX_TREE_NUM; i++) {
        if (M.elem[i].used) {
            cout << " - " << M.elem[i].name << endl;
        }
    }

    if (M.length == 0) {
        cout << "暂无已管理的二叉树。" << endl;
    }
}

/*======================
  输入辅助函数
======================*/

/*
    输入先序创建二叉树所需的序列
*/
void InputDefinition(TElemType definition[]) {
    int n;

    cout << "请输入先序序列的元素个数，包括空结点。" << endl;
    cout << "空结点的 key 输入 0 或 -1：";
    cin >> n;

    for (int i = 0; i < n; i++) {
        cout << "第 " << i + 1 << " 个元素，请输入 key 和 others：";
        cin >> definition[i].key >> definition[i].others;
    }
}

/*
    输出当前二叉树的全部信息
*/
void PrintTreeInfo(BiTree T) {
    cout << "先序遍历：";
    PreOrderTraverse(T, Visit);
    cout << endl;

    cout << "中序遍历：";
    InOrderTraverse(T, Visit);
    cout << endl;

    cout << "后序遍历：";
    PostOrderTraverse(T, Visit);
    cout << endl;

    cout << "层序遍历：";
    LevelOrderTraverse(T, Visit);
    cout << endl;

    cout << "二叉树深度：" << BiTreeDepth(T) << endl;
}

/*======================
  菜单函数
======================*/
void ShowMenu() {
    cout << "\n========== 二叉树演示系统 ==========\n";
    cout << "1. 创建二叉树\n";
    cout << "2. 销毁二叉树\n";
    cout << "3. 清空二叉树\n";
    cout << "4. 判断二叉树是否为空\n";
    cout << "5. 求二叉树深度\n";
    cout << "6. 查找结点\n";
    cout << "7. 给结点赋值\n";
    cout << "8. 获得兄弟结点\n";
    cout << "9. 插入结点\n";
    cout << "10. 删除结点\n";
    cout << "11. 先序遍历\n";
    cout << "12. 中序遍历\n";
    cout << "13. 后序遍历\n";
    cout << "14. 层序遍历\n";
    cout << "15. 求最大路径和\n";
    cout << "16. 求最近公共祖先\n";
    cout << "17. 翻转二叉树\n";
    cout << "18. 保存二叉树到文件\n";
    cout << "19. 从文件加载二叉树\n";
    cout << "20. 显示当前二叉树全部信息\n";
    cout << "21. 将当前二叉树加入多树管理\n";
    cout << "22. 查看已管理的二叉树列表\n";
    cout << "23. 切换到某棵已管理的二叉树\n";
    cout << "24. 删除某棵已管理的二叉树\n";
    cout << "0. 退出系统\n";
    cout << "====================================\n";
    cout << "请选择：";
}

/*======================
  主函数
======================*/
int main() {
    BiTree T = NULL;

    TreeManager manager;
    InitManager(manager);

    int choice;
    char currentName[50] = "当前工作树";

    TElemType definition[1000];

    while (1) {
        ShowMenu();
        cin >> choice;

        if (choice == 0) {
            break;
        }

        switch (choice) {
        case 1: {
            ClearBiTree(T);
            InputDefinition(definition);

            if (CreateBiTree(T, definition) == OK)
                cout << "创建成功。" << endl;
            else
                cout << "创建失败：存在重复关键字。" << endl;

            break;
        }

        case 2: {
            DestroyBiTree(T);
            cout << "销毁成功。" << endl;
            break;
        }

        case 3: {
            ClearBiTree(T);
            cout << "清空成功。" << endl;
            break;
        }

        case 4: {
            cout << (BiTreeEmpty(T) ? "二叉树为空。" : "二叉树不为空。") << endl;
            break;
        }

        case 5: {
            cout << "二叉树深度：" << BiTreeDepth(T) << endl;
            break;
        }

        case 6: {
            KeyType e;

            cout << "请输入要查找的关键字：";
            cin >> e;

            BiTree p = LocateNode(T, e);

            if (p) {
                cout << "找到结点：";
                PrintElem(p->data);
                cout << endl;
            } else {
                cout << "未找到该结点。" << endl;
            }

            break;
        }

        case 7: {
            KeyType e;
            TElemType value;

            cout << "请输入要赋值的目标结点关键字：";
            cin >> e;

            cout << "请输入新的值，格式为 key others：";
            cin >> value.key >> value.others;

            if (Assign(T, e, value) == OK)
                cout << "赋值成功。" << endl;
            else
                cout << "赋值失败，可能是结点不存在或新关键字重复。" << endl;

            break;
        }

        case 8: {
            KeyType e;

            cout << "请输入关键字 e：";
            cin >> e;

            BiTree p = GetSibling(T, e);

            if (p) {
                cout << "兄弟结点为：";
                PrintElem(p->data);
                cout << endl;
            } else {
                cout << "没有兄弟结点，或者该结点不存在。" << endl;
            }

            break;
        }

        case 9: {
            KeyType e;
            int LR;
            TElemType c;

            cout << "请输入插入位置参考结点的关键字 e：";
            cin >> e;

            cout << "请输入 LR，-1 表示作为新的根结点插入，0 表示插入到左子树，1 表示插入到右子树：";
            cin >> LR;

            cout << "请输入新结点，格式为 key others：";
            cin >> c.key >> c.others;

            if (InsertNode(T, e, LR, c) == OK)
                cout << "插入成功。" << endl;
            else
                cout << "插入失败，可能是关键字重复、参考结点不存在或 LR 输入错误。" << endl;

            break;
        }

        case 10: {
            KeyType e;

            cout << "请输入要删除的结点关键字：";
            cin >> e;

            if (DeleteNode(T, e) == OK)
                cout << "删除成功。" << endl;
            else
                cout << "删除失败，该结点可能不存在。" << endl;

            break;
        }

        case 11: {
            cout << "先序遍历：";
            PreOrderTraverse(T, Visit);
            cout << endl;
            break;
        }

        case 12: {
            cout << "中序遍历：";
            InOrderTraverse(T, Visit);
            cout << endl;
            break;
        }

        case 13: {
            cout << "后序遍历：";
            PostOrderTraverse(T, Visit);
            cout << endl;
            break;
        }

        case 14: {
            cout << "层序遍历：";
            LevelOrderTraverse(T, Visit);
            cout << endl;
            break;
        }

        case 15: {
            if (!T)
                cout << "空树没有最大路径和。" << endl;
            else
                cout << "最大路径和，即从根结点到叶子结点的最大路径和为：" << MaxPathSum(T) << endl;

            break;
        }

        case 16: {
            KeyType e1;
            KeyType e2;

            cout << "请输入两个关键字 e1 和 e2：";
            cin >> e1 >> e2;

            if (!Exists(T, e1) || !Exists(T, e2)) {
                cout << "至少有一个结点不存在。" << endl;
            } else {
                BiTree p = LowestCommonAncestor(T, e1, e2);

                if (p) {
                    cout << "最近公共祖先为：";
                    PrintElem(p->data);
                    cout << endl;
                } else {
                    cout << "未找到最近公共祖先。" << endl;
                }
            }

            break;
        }

        case 17: {
            InvertTree(T);
            cout << "二叉树翻转成功。" << endl;
            break;
        }

        case 18: {
            char fname[100];

            cout << "请输入文件名：";
            cin >> fname;

            if (SaveBiTree(T, fname) == OK)
                cout << "保存成功。" << endl;
            else
                cout << "保存失败，可能是文件无法打开。" << endl;

            break;
        }

        case 19: {
            char fname[100];

            cout << "请输入文件名：";
            cin >> fname;

            if (LoadBiTree(T, fname) == OK)
                cout << "加载成功。" << endl;
            else
                cout << "加载失败，可能是文件不存在或格式错误。" << endl;

            break;
        }

        case 20: {
            PrintTreeInfo(T);
            break;
        }

        case 21: {
            char name[50];

            cout << "请输入要保存到多树管理中的树名：";
            cin >> name;

            if (AddTree(manager, name, T) == OK)
                cout << "加入成功。" << endl;
            else
                cout << "加入失败，可能是重名或管理空间已满。" << endl;

            break;
        }

        case 22: {
            ListTrees(manager);
            break;
        }

        case 23: {
            char name[50];

            cout << "请输入要切换到的树名：";
            cin >> name;

            int pos = FindTreeIndex(manager, name);

            if (pos == -1) {
                cout << "未找到该二叉树。" << endl;
            } else {
                ClearBiTree(T);
                T = CloneTree(manager.elem[pos].T);
                strcpy(currentName, name);

                cout << "已切换到二叉树：" << currentName << endl;
            }

            break;
        }

        case 24: {
            char name[50];

            cout << "请输入要删除的树名：";
            cin >> name;

            if (RemoveTree(manager, name) == OK)
                cout << "删除成功。" << endl;
            else
                cout << "删除失败，该树可能不存在。" << endl;

            break;
        }

        default:
            cout << "无效选项，请重新输入。" << endl;
        }
    }

    ClearBiTree(T);

    for (int i = 0; i < MAX_TREE_NUM; i++) {
        if (manager.elem[i].used) {
            DestroyBiTree(manager.elem[i].T);
        }
    }

    cout << "系统已退出。" << endl;

    return 0;
}

