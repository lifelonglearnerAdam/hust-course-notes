#include <cstdio>
#define _CRT_SECURE_NO_WARNINGS
#include <stdlib.h>
#include<string.h>
#include <iostream>
#include <stdio.h>
using namespace std;
#define TRUE 1
#define FALSE 0
#define OK 1
#define ERROR 0
#define INFEASIBLE -1
#define OVERFLOW -2
typedef int status;
#define LIST_INIT_SIZE 100
#define LISTINCREMENT  10
typedef int ElemType;
typedef struct {
    ElemType* elem;
    int length;
    int listsize;
} SqList;
typedef struct {
    struct {
        char name[30];
        SqList L;
    } elem[10];
    int length;
} LISTS;
LISTS Lists;

status InitList(SqList& L)
{
    if (L.elem) return INFEASIBLE;
    L.elem = (ElemType*)malloc(LIST_INIT_SIZE * sizeof(ElemType));
    if (!L.elem) return OVERFLOW;
    L.length = 0;
    L.listsize = LIST_INIT_SIZE;
    return OK;
}

status DestroyList(SqList& L)
{
    if (!L.elem) return INFEASIBLE;
    free(L.elem);
    L.elem = NULL;
    L.length = 0;
    L.listsize = 0;
    return OK;
}

status ClearList(SqList& L)
{
    if (!L.elem) return INFEASIBLE;
    L.length = 0;
    return OK;
}

status ListEmpty(SqList L)
{
    if (!L.elem) return INFEASIBLE;
    return (L.length == 0) ? TRUE : FALSE;
}

status ListLength(SqList L)
{
    if (!L.elem) return INFEASIBLE;
    return L.length;
}

status GetElem(SqList L,int i,ElemType &e)
{
    if (!L.elem) return INFEASIBLE;
    if (i < 1 || i > L.length) return ERROR;
    e = L.elem[i - 1];
    return OK;    
}

int LocateElem(SqList L,ElemType e)
{
    if (!L.elem) return INFEASIBLE;
    for (int i = 0 ; i < L.length ; ++i) {
        if (L.elem[i] == e) return i + 1;
    }
    return 0;
}

status PriorElem(SqList L,ElemType e,ElemType &pre)
{
    if (!L.elem) return INFEASIBLE;
    int i = LocateElem(L,e);
    if (i <= 1) return ERROR;
    pre = L.elem[i - 2];
    return OK;
}

status NextElem(SqList L,ElemType e,ElemType &next)
{
    if (!L.elem) return INFEASIBLE;
    int i = LocateElem(L,e);
    if (i == 0 || i == L.length) return ERROR;
    next = L.elem[i];
    return OK;
}

status ListInsert(SqList &L,int i,ElemType e)
{
    if (!L.elem) return INFEASIBLE;
    if (i < 1 || i > L.length + 1) return ERROR;
    if (L.length >= L.listsize) {
        ElemType* newbase = (ElemType*)realloc(L.elem,(L.listsize + LISTINCREMENT) * sizeof(ElemType));
        if (!newbase) return OVERFLOW;
        L.elem = newbase;
        L.listsize += LISTINCREMENT;
    }
    for (int j = L.length ; j >= i ; --j) {
        L.elem[j] = L.elem[j - 1];
    }
    L.elem[i - 1] = e;
    ++L.length;
    return OK;
}

status ListDelete(SqList &L,int i,ElemType &e)
{
    if (!L.elem) return INFEASIBLE;
    if (i < 1 || i > L.length) return ERROR;
    e = L.elem[i - 1];
    for (int j = i - 1 ; j < L.length - 1; ++j) {
        L.elem[j] = L.elem[j + 1];
    }
    --L.length;
    return OK;
}

status ListTraverse(SqList L)
{
    if (!L.elem) return INFEASIBLE;
    for (int i = 0 ; i < L.length ; ++i) {
        printf("%d", L.elem[i]);
        if (i != L.length - 1) printf(" ");
    }
    return OK;
}

status SaveList(SqList L,char FileName[])
{
    if (!L.elem) return INFEASIBLE;
    FILE *fp = fopen(FileName,"w");
    if (!fp) return ERROR;
    fprintf(fp, "%d", L.length);
    for (int i = 0 ; i < L.length ; ++i) {
        fprintf(fp, "%d ", L.elem[i]);
    }
    fclose(fp);
    return OK;
}

status LoadList(SqList &L,char FileName[])
{
    if (L.elem) return INFEASIBLE;
    FILE *fp = fopen(FileName,"r");
    if (!fp) return ERROR;
    L.elem = (ElemType*)malloc(LIST_INIT_SIZE * sizeof(ElemType));
    if (!L.elem) return OVERFLOW;
    L.length = 0;
    L.listsize = LIST_INIT_SIZE;
    fscanf(fp, "%d", &L.length);
    for (int i = 0 ; i < L.length ; ++i) {
        fscanf(fp, "%d", &L.elem[i]);
    }
    fclose(fp);
    return OK;
}

status AddList(LISTS &Lists,char ListName[])
{
    if (Lists.length >= 10) return ERROR;
    status res = InitList(Lists.elem[Lists.length].L);
    if (res != OK) return res;
    strcpy(Lists.elem[Lists.length].name, ListName);
    ++Lists.length;
    return OK;
}

status RemoveList(LISTS &Lists,char ListName[])
{
    int flag = -1;
    for (int i = 0 ; i < Lists.length ; ++i) {
        if (strcmp(Lists.elem[i].name, ListName) == 0) {
            flag = i;
            break;
        }
    }
    if (flag == -1) return ERROR;
    DestroyList(Lists.elem[flag].L);
    for (int i = flag ; i < Lists.length - 1 ; ++i) {
        Lists.elem[i] = Lists.elem[i + 1];
    }
    --Lists.length;
    return OK;
}

int LocateList(LISTS Lists,char ListName[])
{
    for (int i = 0 ; i < Lists.length ; ++i) {
        if (strcmp(Lists.elem[i].name, ListName) == 0) return i + 1;
    }
    return 0;
}

int MaxSubArray(SqList L) 
{
    if (!L.elem || L.length == 0) return INFEASIBLE;
    int maxSum = L.elem[0];
    int currentSum = L.elem[0];
    for (int i = 1 ; i < L.length ; ++i) {
        currentSum = (currentSum + L.elem[i] > L.elem[i]) ? currentSum + L.elem[i] : L.elem[i];
        if (currentSum > maxSum) maxSum = currentSum;
    }
    return maxSum;
}

int SubArrayNum(SqList L, int k)       
{
    if (!L.elem || L.length == 0) return INFEASIBLE;
    int count = 0;
    for (int i = 0 ; i < L.length ; ++i) {
        int sum = 0;
        for (int j = i ; j < L.length ; ++j) {
            sum += L.elem[j];
            if (sum == k) ++count;
        }
    }
    return count;
}

status SortList(SqList &L) 
{
    if (!L.elem) return INFEASIBLE;
    for (int i = 0 ; i < L.length - 1; ++i) {
        for (int j = 0 ; j < L.length - 1 - i ; ++j) {
            if (L.elem[j] > L.elem[j + 1]) {
                ElemType temp = L.elem[j];
                L.elem[j] = L.elem[j + 1];
                L.elem[j + 1] = temp;
            }
        }
    }
    return OK;
}

void ShowMenu() 
{
    printf("========= Linear List Menu ===========\n");
    printf("1. InitList        2. DestroyList\n");
    printf("3. ClearList       4. ListEmpty\n");
    printf("5. ListLength      6. GetElem\n");
    printf("7. LocateElem      8. PriorElem\n");
    printf("9. NextElem        10. ListInsert\n");
    printf("11. ListDelete     12. ListTraverse\n");
    printf("13. SaveList       14. LoadList\n");
    printf("15. MaxSubArray    16. SubArrayNum\n");
    printf("17. SortList       18. AddList\n"); 
    printf("19. RemoveList     20. LocateList\n");
    printf("21. ShowAllLists   0. Exit\n"); 
    printf("======================================\n");
    printf("Please select [0~21]: \n");
}

void ShowAllLists() 
{
    printf("Current Lists:\n");
    if (Lists.length == 0) {
        printf("No lists.\n");
        return;
    }
    for (int i = 0 ; i < Lists.length ; ++i) {
        printf("%d. %s (Length: %d)\n", i + 1, Lists.elem[i].name, Lists.elem[i].L.elem ? Lists.elem[i].L.length : 0);
    }
}

int SelectList() 
{
    char name[30];
    printf("Enter list name: \n");
    scanf("%s", name);
    int index = LocateList(Lists, name);
    if (index == 0) {
        printf("List not found!\n");
        return -1;
    } 
    return index - 1;
}

int main() 
{
    Lists.length = 0;
    int choice, pos, e, k, result;
    char filename[50], listname[30];
    while (1) {
        ShowMenu();
        if (scanf("%d", &choice) != 1) {
            break;
        }
        if (choice == 0) {
            printf("Thank you!\n");
            break;
        }

        int idx;
        switch (choice) {
            case 1:
                idx = SelectList();
                if (idx >= 0) {
                    result = InitList(Lists.elem[idx].L);
                    printf(result == OK ? "Init success!\n" : "Init failed!\n");
                }
                break;
            case 2:
                idx = SelectList();
                if (idx >= 0) {
                    result = DestroyList(Lists.elem[idx].L);
                    printf(result == OK ? "Destroy success!\n" : "Destroy failed!\n");
                }
                break;
            case 3:
                idx = SelectList();
                if (idx >= 0) {
                    result = ClearList(Lists.elem[idx].L);
                    printf(result == OK ? "Clear success!\n" : "Clear failed!\n");
                }
                break;
            case 4:
                idx = SelectList();
                if (idx >= 0) {
                    result = ListEmpty(Lists.elem[idx].L);
                    if (result == TRUE) printf("List is empty!\n");
                    else if (result == FALSE) printf("List is not empty!\n");
                    else printf("List does not exist!\n");
                }
                break;
            case 5:
                idx = SelectList();
                if (idx >= 0) {
                    result = ListLength(Lists.elem[idx].L);
                    if (result >= 0) printf("List length: %d\n", result);
                    else printf("List does not exist!\n");
                }
                break;
            case 6:
                idx = SelectList();
                if (idx >= 0) {
                    printf("Enter position: \n");
                    scanf("%d", &pos);
                    result = GetElem(Lists.elem[idx].L, pos, e);
                    if (result == OK) printf("Element at %d: %d\n", pos, e);
                    else printf("Get failed!\n");
                }
                break;
            case 7:
                idx = SelectList();
                if (idx >= 0) {
                    printf("Enter element value: \n");
                    scanf("%d", &e);
                    result = LocateElem(Lists.elem[idx].L, e);
                    if (result > 0) printf("Element position: %d\n", result);
                    else printf("Element not found!\n");
                }
                break;
            case 8:
                idx = SelectList();
                if (idx >= 0) {
                    printf("Enter current element: \n");
                    scanf("%d", &e);
                    int pre;
                    result = PriorElem(Lists.elem[idx].L, e, pre);
                    if (result == OK) printf("Prior element: %d\n", pre);
                    else printf("Get prior failed!\n");
                }
                break;
            case 9:
                idx = SelectList();
                if (idx >= 0) {
                    printf("Enter current element: \n");
                    scanf("%d", &e);
                    int next;
                    result = NextElem(Lists.elem[idx].L, e, next);
                    if (result == OK) printf("Next element: %d\n", next);
                    else printf("Get next failed!\n");
                }
                break;
            case 10:
                idx = SelectList();
                if (idx >= 0) {
                    printf("Enter position and value: \n");
                    scanf("%d %d", &pos, &e);
                    result = ListInsert(Lists.elem[idx].L, pos, e);
                    printf(result == OK ? "Insert success!\n" : "Insert failed!\n");
                }
                break;
            case 11:
                idx = SelectList();
                if (idx >= 0) {
                    printf("Enter position: \n");
                    scanf("%d", &pos);
                    result = ListDelete(Lists.elem[idx].L, pos, e);
                    if (result == OK) printf("Delete success! Deleted: %d\n", e);
                    else printf("Delete failed!\n");
                }
                break;
            case 12:
                idx = SelectList();
                if (idx >= 0) {
                    printf("List elements: \n");
                    ListTraverse(Lists.elem[idx].L);
                    printf("");
                }
                break;
            case 13:
                idx = SelectList();
                if (idx >= 0) {
                    printf("Enter filename: \n");
                    scanf("%s", filename);
                    result = SaveList(Lists.elem[idx].L, filename);
                    printf(result == OK ? "Save success!\n" : "Save failed!\n");
                }
                break;
            case 14:
                idx = SelectList();
                if (idx >= 0) {
                    printf("Enter filename: \n");
                    scanf("%s", filename);
                    result = LoadList(Lists.elem[idx].L, filename);
                    printf(result == OK ? "Load success!\n" : "Load failed!\n");
                }
                break;  
            case 15:
                idx = SelectList();
                if (idx >= 0) {
                    result = MaxSubArray(Lists.elem[idx].L);
                    if (result != INFEASIBLE) printf("Max subarray sum: %d\n", result);
                    else printf("Operation failed!\n");
                }
                break;
            case 16:
                idx = SelectList();
                if (idx >= 0) {
                    printf("Enter target sum K: \n");
                    scanf("%d", &k);
                    result = SubArrayNum(Lists.elem[idx].L, k);
                    if (result >= 0) printf("Subarray count with sum %d: %d\n", k, result);
                    else printf("Operation failed!\n");
                }
                break;
            case 17:
                idx = SelectList();
                if (idx >= 0) {
                    result = SortList(Lists.elem[idx].L);
                    printf(result == OK ? "Sort success!\n" : "Sort failed!");
                }
                break;
            case 18:
                printf("Enter new list name: \n");
                scanf("%s", listname);
                result = AddList(Lists, listname);
                printf(result == OK ? "Add success!\n" : "Add failed!\n");
                break;
            case 19:
                printf("Enter list name to remove: \n");
                scanf("%s", listname);
                result = RemoveList(Lists, listname);
                printf(result == OK ? "Remove success!\n" : "Remove failed!\n");
                break;
            case 20:
                printf("Enter list name to locate: \n");
                scanf("%s", listname);
                result = LocateList(Lists, listname);
                if (result > 0) printf("List position: %d\n", result);
                else printf("List not found!\n");
                break;
            case 21:
                ShowAllLists();
                break;
            default:
                printf("Invalid choice!\n");
        }
    }
    return 0;
}
