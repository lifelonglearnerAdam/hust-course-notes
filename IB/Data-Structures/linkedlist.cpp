#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <direct.h>

#define TRUE 1
#define FALSE 0
#define OK 1
#define ERROR 0
#define INFEASIBLE -1
#define OVERFLOW -2

#define MAX_LIST_NUM 10
#define MAX_NAME_LEN 30

typedef int status;
typedef int ElemType;

/*
    单链表结点定义
*/
typedef struct LNode {
    ElemType data;
    struct LNode *next;
} LNode, *LinkList;

/*
    多链表管理结构
*/
typedef struct {
    struct {
        char name[MAX_NAME_LEN];
        LinkList L;
    } elem[MAX_LIST_NUM];
    int length;
} LISTS;

LISTS Lists;

/*
    访问函数，用于遍历时输出元素
*/
void visit(ElemType e) {
    printf("%d ", e);
}

/*
    清空链表，但保留头结点
*/
status ClearList(LinkList &L) {
    if (L == NULL) return INFEASIBLE;

    LinkList p = L->next;
    LinkList q;

    while (p != NULL) {
        q = p->next;
        free(p);
        p = q;
    }

    L->next = NULL;
    return OK;
}

/*
    初始化链表
*/
status InitList(LinkList &L) {
    if (L != NULL) {
        ClearList(L);
        return OK;
    }

    L = (LinkList)malloc(sizeof(LNode));
    if (L == NULL) return OVERFLOW;

    L->next = NULL;
    return OK;
}

/*
    销毁链表，包括头结点
*/
status DestroyList(LinkList &L) {
    if (L == NULL) return INFEASIBLE;

    LinkList p = L;
    LinkList q;

    while (p != NULL) {
        q = p->next;
        free(p);
        p = q;
    }

    L = NULL;
    return OK;
}

/*
    判断链表是否为空
*/
status ListEmpty(LinkList L) {
    if (L == NULL) return INFEASIBLE;

    if (L->next == NULL)
        return TRUE;
    else
        return FALSE;
}

/*
    求链表长度
*/
int ListLength(LinkList L) {
    if (L == NULL) return INFEASIBLE;

    int count = 0;
    LinkList p = L->next;

    while (p != NULL) {
        count++;
        p = p->next;
    }

    return count;
}

/*
    获取第 i 个元素
*/
status GetElem(LinkList L, int i, ElemType &e) {
    if (L == NULL) return INFEASIBLE;
    if (i <= 0) return ERROR;

    LinkList p = L->next;
    int j = 1;

    while (p != NULL && j < i) {
        p = p->next;
        j++;
    }

    if (p == NULL) return ERROR;

    e = p->data;
    return OK;
}

/*
    查找元素 e 的位置
*/
status LocateElem(LinkList L, ElemType e) {
    if (L == NULL) return INFEASIBLE;

    int i = 1;
    LinkList p = L->next;

    while (p != NULL) {
        if (p->data == e) {
            return i;
        }

        p = p->next;
        i++;
    }

    return ERROR;
}

/*
    获取元素 e 的前驱元素
*/
status PriorElem(LinkList L, ElemType e, ElemType &pre) {
    if (L == NULL) return INFEASIBLE;
    if (L->next == NULL) return ERROR;

    LinkList p = L->next;

    if (p->data == e) return ERROR;

    while (p->next != NULL) {
        if (p->next->data == e) {
            pre = p->data;
            return OK;
        }

        p = p->next;
    }

    return ERROR;
}

/*
    获取元素 e 的后继元素
*/
status NextElem(LinkList L, ElemType e, ElemType &next) {
    if (L == NULL) return INFEASIBLE;
    if (L->next == NULL) return ERROR;

    LinkList p = L->next;

    while (p->next != NULL) {
        if (p->data == e) {
            next = p->next->data;
            return OK;
        }

        p = p->next;
    }

    return ERROR;
}

/*
    在第 i 个位置插入元素 e
*/
status ListInsert(LinkList &L, int i, ElemType e) {
    if (L == NULL) return INFEASIBLE;
    if (i <= 0) return ERROR;

    LinkList p = L;
    int j = 0;

    while (p != NULL && j < i - 1) {
        p = p->next;
        j++;
    }

    if (p == NULL) return ERROR;

    LinkList s = (LinkList)malloc(sizeof(LNode));
    if (s == NULL) return OVERFLOW;

    s->data = e;
    s->next = p->next;
    p->next = s;

    return OK;
}

/*
    删除第 i 个元素
*/
status ListDelete(LinkList &L, int i, ElemType &e) {
    if (L == NULL) return INFEASIBLE;
    if (i <= 0) return ERROR;

    LinkList p = L;
    int j = 0;

    while (p->next != NULL && j < i - 1) {
        p = p->next;
        j++;
    }

    if (p->next == NULL) return ERROR;

    LinkList q = p->next;
    p->next = q->next;
    e = q->data;
    free(q);

    return OK;
}

/*
    遍历链表：依次对每个元素调用 visit 函数
*/
status ListTraverse(LinkList L, void (*visit)(ElemType)) {
    if (L == NULL) return INFEASIBLE;

    LinkList p = L->next;

    if (p == NULL) {
        puts("空链表。");
        return OK;
    }

    while (p != NULL) {
        visit(p->data);
        p = p->next;
    }

    puts("");
    return OK;
}

/*
    附加功能 1：链表翻转
    函数名：reverseList
    功能：将链表原地翻转
*/
status reverseList(LinkList &L) {
    if (L == NULL) return INFEASIBLE;

    LinkList prev = NULL;
    LinkList cur = L->next;
    LinkList nextNode = NULL;

    while (cur != NULL) {
        nextNode = cur->next;
        cur->next = prev;
        prev = cur;
        cur = nextNode;
    }

    L->next = prev;

    return OK;
}

/*
    附加功能 2：删除倒数第 n 个结点
    函数名：RemoveNthFromEnd
*/
status RemoveNthFromEnd(LinkList &L, int n, ElemType &deletedValue) {
    if (L == NULL) return INFEASIBLE;
    if (L->next == NULL) return ERROR;
    if (n <= 0) return ERROR;

    LinkList fast = L;
    LinkList slow = L;

    for (int i = 0; i < n; i++) {
        if (fast->next == NULL) {
            return ERROR;
        }
        fast = fast->next;
    }

    while (fast->next != NULL) {
        fast = fast->next;
        slow = slow->next;
    }

    LinkList q = slow->next;
    slow->next = q->next;
    deletedValue = q->data;
    free(q);

    return OK;
}

/*
    附加功能 3：链表升序排序
    函数名：sortList
*/
status sortList(LinkList &L) {
    if (L == NULL) return INFEASIBLE;
    if (L->next == NULL) return OK;

    LinkList p;
    LinkList q;

    for (p = L->next; p != NULL; p = p->next) {
        for (q = p->next; q != NULL; q = q->next) {
            if (p->data > q->data) {
                ElemType temp = p->data;
                p->data = q->data;
                q->data = temp;
            }
        }
    }

    return OK;
}

/*
    求最大连续子数组和
*/
int MaxSubArray(LinkList L) {
    if (L == NULL || L->next == NULL) return INFEASIBLE;

    LinkList p = L->next;

    int maxSum = p->data;
    int currentSum = p->data;

    p = p->next;

    while (p != NULL) {
        if (currentSum > 0) {
            currentSum = currentSum + p->data;
        } else {
            currentSum = p->data;
        }

        if (currentSum > maxSum) {
            maxSum = currentSum;
        }

        p = p->next;
    }

    return maxSum;
}

/*
    统计和为 k 的连续子数组个数
*/
int SubArrayNum(LinkList L, int k) {
    if (L == NULL || L->next == NULL) return INFEASIBLE;

    int count = 0;
    LinkList p = L->next;

    while (p != NULL) {
        int sum = 0;
        LinkList q = p;

        while (q != NULL) {
            sum += q->data;

            if (sum == k) {
                count++;
            }

            q = q->next;
        }

        p = p->next;
    }

    return count;
}

/*
    附加功能 4：保存链表到文件

    文件格式设计：
    第一行：链表长度 n
    第二行：依次保存 n 个元素

    例如：
    5
    10 20 30 40 50
*/
status SaveList(LinkList L, char FileName[]) {
    if (L == NULL) return INFEASIBLE;

    FILE *fp = fopen(FileName, "w");
    if (fp == NULL) return ERROR;

    int len = ListLength(L);
    fprintf(fp, "%d\n", len);

    LinkList p = L->next;

    while (p != NULL) {
        fprintf(fp, "%d ", p->data);
        p = p->next;
    }

    fprintf(fp, "\n");

    fclose(fp);

    char fullpath[MAX_PATH];

    if (_fullpath(fullpath, FileName, MAX_PATH) != NULL) {
        printf("文件已保存到：%s\n", fullpath);
    }

    return OK;
}

/*
    从文件加载链表

    说明：
    如果当前链表不存在，则先创建；
    如果当前链表已存在，则先清空再加载。
*/
status LoadList(LinkList &L, char FileName[]) {
    FILE *fp = fopen(FileName, "r");
    if (fp == NULL) return ERROR;

    if (L == NULL) {
        L = (LinkList)malloc(sizeof(LNode));
        if (L == NULL) {
            fclose(fp);
            return OVERFLOW;
        }
        L->next = NULL;
    } else {
        ClearList(L);
    }

    int len;
    if (fscanf(fp, "%d", &len) != 1) {
        fclose(fp);
        return ERROR;
    }

    if (len < 0) {
        fclose(fp);
        return ERROR;
    }

    LinkList tail = L;

    for (int i = 0; i < len; i++) {
        ElemType e;

        if (fscanf(fp, "%d", &e) != 1) {
            fclose(fp);
            return ERROR;
        }

        LinkList s = (LinkList)malloc(sizeof(LNode));

        if (s == NULL) {
            fclose(fp);
            return OVERFLOW;
        }

        s->data = e;
        s->next = NULL;

        tail->next = s;
        tail = s;
    }

    fclose(fp);
    return OK;
}

/*
    初始化多链表管理器
*/
void InitListsManager(LISTS &Lists) {
    Lists.length = 0;

    for (int i = 0; i < MAX_LIST_NUM; i++) {
        Lists.elem[i].L = NULL;
        strcpy(Lists.elem[i].name, "");
    }
}

/*
    根据名称查找链表，返回下标，找不到返回 -1
*/
int FindListIndex(LISTS Lists, char ListName[]) {
    for (int i = 0; i < Lists.length; i++) {
        if (strcmp(Lists.elem[i].name, ListName) == 0) {
            return i;
        }
    }

    return -1;
}

/*
    附加功能 5：添加一个新链表到多链表管理器
*/
status AddList(LISTS &Lists, char ListName[]) {
    if (Lists.length >= MAX_LIST_NUM) return ERROR;

    if (FindListIndex(Lists, ListName) != -1) {
        return ERROR;
    }

    Lists.elem[Lists.length].L = NULL;

    status result = InitList(Lists.elem[Lists.length].L);
    if (result != OK) return result;

    strcpy(Lists.elem[Lists.length].name, ListName);
    Lists.length++;

    return OK;
}

/*
    附加功能 5：从多链表管理器中删除一个链表
*/
status RemoveList(LISTS &Lists, char ListName[]) {
    int index = FindListIndex(Lists, ListName);

    if (index == -1) return ERROR;

    DestroyList(Lists.elem[index].L);

    for (int i = index; i < Lists.length - 1; i++) {
        Lists.elem[i] = Lists.elem[i + 1];
    }

    Lists.length--;

    Lists.elem[Lists.length].L = NULL;
    strcpy(Lists.elem[Lists.length].name, "");

    return OK;
}

/*
    根据链表名称查找链表位置，返回从 1 开始的位置
*/
int LocateList(LISTS Lists, char ListName[]) {
    int index = FindListIndex(Lists, ListName);

    if (index == -1) return 0;

    return index + 1;
}

/*
    显示当前所有链表
*/
void ShowAllLists() {
    puts("当前管理的所有链表：");

    if (Lists.length == 0) {
        puts("暂无链表。");
        return;
    }

    for (int i = 0; i < Lists.length; i++) {
        int len = ListLength(Lists.elem[i].L);
        printf("%d. 链表名：%s，长度：%d\n", i + 1, Lists.elem[i].name, len >= 0 ? len : 0);
    }
}

/*
    选择一个链表，并返回它的下标
*/
int SelectList() {
    char name[MAX_NAME_LEN];

    puts("请输入链表名称：");
    scanf("%s", name);

    int index = FindListIndex(Lists, name);

    if (index == -1) {
        puts("未找到该链表！");
        return -1;
    }

    return index;
}

/*
    显示菜单
*/
void ShowMenu() {
    puts("");
    puts("========== 线性表 / 单链表管理系统 ==========");
    puts("1. 初始化链表");
    puts("2. 销毁链表");
    puts("3. 清空链表");
    puts("4. 判断链表是否为空");
    puts("5. 求链表长度");
    puts("6. 获取指定位置元素");
    puts("7. 查找元素位置");
    puts("8. 获取前驱元素");
    puts("9. 获取后继元素");
    puts("10. 插入元素");
    puts("11. 删除指定位置元素");
    puts("12. 遍历输出链表");
    puts("13. 保存链表到文件");
    puts("14. 从文件加载链表");
    puts("15. 最大连续子数组和");
    puts("16. 和为 K 的连续子数组个数");
    puts("17. 链表升序排序");
    puts("18. 添加一个新链表");
    puts("19. 删除一个链表");
    puts("20. 查找链表位置");
    puts("21. 显示所有链表");
    puts("22. 链表翻转");
    puts("23. 删除倒数第 n 个结点");
    puts("0. 退出系统");
    puts("============================================");
    puts("请选择功能编号 [0~23]：");
}

int main() {
    InitListsManager(Lists);

    int choice;
    int pos;
    int e;
    int k;
    int n;
    int result;

    char filename[50];
    char listname[MAX_NAME_LEN];

    while (1) {
        ShowMenu();

        if (scanf("%d", &choice) != 1) {
            puts("输入错误，程序结束。");
            break;
        }

        if (choice == 0) {
            puts("感谢使用，系统已退出！");
            break;
        }

        int idx;

        switch (choice) {
            case 1:
                idx = SelectList();

                if (idx >= 0) {
                    result = InitList(Lists.elem[idx].L);

                    if (result == OK)
                        puts("初始化成功！");
                    else
                        puts("初始化失败！");
                }

                break;

            case 2:
                idx = SelectList();

                if (idx >= 0) {
                    result = DestroyList(Lists.elem[idx].L);

                    if (result == OK)
                        puts("销毁成功！");
                    else
                        puts("销毁失败！");
                }

                break;

            case 3:
                idx = SelectList();

                if (idx >= 0) {
                    result = ClearList(Lists.elem[idx].L);

                    if (result == OK)
                        puts("清空成功！");
                    else
                        puts("清空失败！");
                }

                break;

            case 4:
                idx = SelectList();

                if (idx >= 0) {
                    result = ListEmpty(Lists.elem[idx].L);

                    if (result == TRUE)
                        puts("链表为空！");
                    else if (result == FALSE)
                        puts("链表不为空！");
                    else
                        puts("链表不存在！");
                }

                break;

            case 5:
                idx = SelectList();

                if (idx >= 0) {
                    result = ListLength(Lists.elem[idx].L);

                    if (result >= 0)
                        printf("链表长度为：%d\n", result);
                    else
                        puts("链表不存在！");
                }

                break;

            case 6:
                idx = SelectList();

                if (idx >= 0) {
                    puts("请输入要获取的位置：");
                    scanf("%d", &pos);

                    result = GetElem(Lists.elem[idx].L, pos, e);

                    if (result == OK)
                        printf("第 %d 个位置的元素为：%d\n", pos, e);
                    else
                        puts("获取失败，位置可能不合法！");
                }

                break;

            case 7:
                idx = SelectList();

                if (idx >= 0) {
                    puts("请输入要查找的元素值：");
                    scanf("%d", &e);

                    result = LocateElem(Lists.elem[idx].L, e);

                    if (result > 0)
                        printf("元素所在位置为：%d\n", result);
                    else
                        puts("未找到该元素！");
                }

                break;

            case 8:
                idx = SelectList();

                if (idx >= 0) {
                    puts("请输入当前元素：");
                    scanf("%d", &e);

                    int pre;

                    result = PriorElem(Lists.elem[idx].L, e, pre);

                    if (result == OK)
                        printf("前驱元素为：%d\n", pre);
                    else
                        puts("获取前驱失败，该元素可能不存在或没有前驱！");
                }

                break;

            case 9:
                idx = SelectList();

                if (idx >= 0) {
                    puts("请输入当前元素：");
                    scanf("%d", &e);

                    int next;

                    result = NextElem(Lists.elem[idx].L, e, next);

                    if (result == OK)
                        printf("后继元素为：%d\n", next);
                    else
                        puts("获取后继失败，该元素可能不存在或没有后继！");
                }

                break;

            case 10:
                idx = SelectList();

                if (idx >= 0) {
                    puts("请输入插入位置和元素值，例如：1 10");
                    scanf("%d %d", &pos, &e);

                    result = ListInsert(Lists.elem[idx].L, pos, e);

                    if (result == OK)
                        puts("插入成功！");
                    else
                        puts("插入失败，位置可能不合法！");
                }

                break;

            case 11:
                idx = SelectList();

                if (idx >= 0) {
                    puts("请输入要删除的位置：");
                    scanf("%d", &pos);

                    result = ListDelete(Lists.elem[idx].L, pos, e);

                    if (result == OK)
                        printf("删除成功！被删除的元素为：%d\n", e);
                    else
                        puts("删除失败，位置可能不合法！");
                }

                break;

            case 12:
                idx = SelectList();

                if (idx >= 0) {
                    puts("链表中的元素为：");
                    ListTraverse(Lists.elem[idx].L, visit);
                }

                break;

            case 13:
                idx = SelectList();

                if (idx >= 0) {
                    puts("请输入文件名：");
                    scanf("%s", filename);

                    result = SaveList(Lists.elem[idx].L, filename);

                    if (result == OK)
                        puts("保存成功！");
                    else
                        puts("保存失败！");
                }

                break;

            case 14:
                idx = SelectList();

                if (idx >= 0) {
                    puts("请输入文件名：");
                    scanf("%s", filename);

                    result = LoadList(Lists.elem[idx].L, filename);

                    if (result == OK)
                        puts("加载成功！");
                    else
                        puts("加载失败！");
                }

                break;

            case 15:
                idx = SelectList();

                if (idx >= 0) {
                    result = MaxSubArray(Lists.elem[idx].L);

                    if (result != INFEASIBLE)
                        printf("最大连续子数组和为：%d\n", result);
                    else
                        puts("操作失败，链表为空或不存在！");
                }

                break;

            case 16:
                idx = SelectList();

                if (idx >= 0) {
                    puts("请输入目标和 K：");
                    scanf("%d", &k);

                    result = SubArrayNum(Lists.elem[idx].L, k);

                    if (result >= 0)
                        printf("和为 %d 的连续子数组个数为：%d\n", k, result);
                    else
                        puts("操作失败，链表为空或不存在！");
                }

                break;

            case 17:
                idx = SelectList();

                if (idx >= 0) {
                    result = sortList(Lists.elem[idx].L);

                    if (result == OK) {
                        puts("排序成功！排序后的链表为：");
                        ListTraverse(Lists.elem[idx].L, visit);
                    } else {
                        puts("排序失败！");
                    }
                }

                break;

            case 18:
                puts("请输入新链表名称：");
                scanf("%s", listname);

                result = AddList(Lists, listname);

                if (result == OK)
                    puts("添加成功！");
                else
                    puts("添加失败！可能是重名或链表数量已满。");

                break;

            case 19:
                puts("请输入要删除的链表名称：");
                scanf("%s", listname);

                result = RemoveList(Lists, listname);

                if (result == OK)
                    puts("删除成功！");
                else
                    puts("删除失败，该链表可能不存在！");

                break;

            case 20:
                puts("请输入要查找的链表名称：");
                scanf("%s", listname);

                result = LocateList(Lists, listname);

                if (result > 0)
                    printf("该链表在多链表管理器中的位置为：%d\n", result);
                else
                    puts("未找到该链表！");

                break;

            case 21:
                ShowAllLists();
                break;

            case 22:
                idx = SelectList();

                if (idx >= 0) {
                    result = reverseList(Lists.elem[idx].L);

                    if (result == OK) {
                        puts("链表翻转成功！翻转后的链表为：");
                        ListTraverse(Lists.elem[idx].L, visit);
                    } else {
                        puts("链表翻转失败！");
                    }
                }

                break;

            case 23:
                idx = SelectList();

                if (idx >= 0) {
                    puts("请输入要删除的倒数第 n 个结点的 n：");
                    scanf("%d", &n);

                    result = RemoveNthFromEnd(Lists.elem[idx].L, n, e);

                    if (result == OK) {
                        printf("删除成功！被删除的元素为：%d\n", e);
                        puts("删除后的链表为：");
                        ListTraverse(Lists.elem[idx].L, visit);
                    } else {
                        puts("删除失败，n 可能不合法或链表为空！");
                    }
                }

                break;

            default:
                puts("无效选项，请重新输入！");
                break;
        }
    }

    for (int i = 0; i < Lists.length; i++) {
        if (Lists.elem[i].L != NULL) {
            DestroyList(Lists.elem[i].L);
        }
    }

    return 0;
}

