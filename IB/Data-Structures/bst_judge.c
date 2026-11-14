#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define YES 1
#define NO 0
typedef int status;
typedef int KeyType; 
typedef struct {
      KeyType  key;
      char others[20];
} TElemType; // binary tree node type definition
typedef struct BiTNode{  // binary linked-list node definition
     TElemType  data;
     struct BiTNode *lchild,*rchild;
} BiTNode, *BiTree;

status JudgeBiTree(BiTree T)
// Determine whether binary tree T is a BST
{
    /********** Begin *********/
    // Use BST property: in-order traversal yields strictly increasing sequence
    if (!T) return YES;
    
    BiTree stack[1000];
    int top = -1;
    int prev_key = -2147483648; // INT_MIN as initial previous key
    
    BiTree p = T;
    while (p || top != -1) {
        while (p) {
            stack[++top] = p;
            p = p->lchild;
        }
        p = stack[top--];
        if (p->data.key <= prev_key) return NO;
        prev_key = p->data.key;
        p = p->rchild;
    }
    return YES;
    /********** End **********/
}

// Helper: build binary tree from input
BiTree createTree() {
    BiTree nodes[1000] = {NULL}; // store all nodes by id
    int id, key;
    char str[10];
    while (scanf("%d %d %s", &id, &key, str) == 3) {
        if (id == 0) break;
        BiTree node = (BiTNode*)malloc(sizeof(BiTNode));
        node->data.key = key;
        strcpy(node->data.others, str);
        node->lchild = node->rchild = NULL;
        nodes[id] = node;
    }
    
    // build parent-child: node i's left child is 2*i, right is 2*i+1
    for (int i = 1; i < 500; i++) {
        if (nodes[i]) {
            if (2*i < 1000 && nodes[2*i]) {
                nodes[i]->lchild = nodes[2*i];
            }
            if (2*i+1 < 1000 && nodes[2*i+1]) {
                nodes[i]->rchild = nodes[2*i+1];
            }
        }
    }
    
    return nodes[1]; // return root node
}

int main() {
    BiTree root = createTree();
    status result = JudgeBiTree(root);
    if (result == YES) {
        printf("YES\n");
    } else {
        printf("NO\n");
    }
    return 0;
}
