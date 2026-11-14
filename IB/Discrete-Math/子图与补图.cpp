#include <stdio.h>
#include <string.h> // For memset

int main() {
    // n: ������, m: ����
    int n, m;
    scanf("%d %d", &n, &m);

    // adj: �洢ԭʼͼ G ���ڽӾ���
    int adj[50][50];
    memset(adj, 0, sizeof(adj));

    // ��ȡ m ���߲�����ڽӾ���
    for (int i = 0; i < m; i++) {
        int u, v;
        scanf("%d %d", &u, &v);
        adj[u - 1][v - 1] = 1;
    }

    // k: ������ͼ�ĵ㼯 V2 �Ĵ�С
    int k;
    scanf("%d", &k);
    
    // comp: �洢��ͼ G_bar ���ڽӾ���
    int comp[50][50];

    /********** Begin **********/
    // Complement graph: flip 0->1 and 1->0 for all non-diagonal positions
    // Diagonal stays 0 (no self-loops)
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            if (i == j) {
                comp[i][j] = 0;              // diagonal = 0
            } else {
                comp[i][j] = 1 - adj[i][j];  // flip: if adj=1 then 0, if adj=0 then 1
            }
        }
    }
    // Induced subgraph: just the top-left k x k of original adj
    // No extra work needed - output section already handles it
    /********** End **********/

    // �����ͼ���ڽӾ���
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            printf("%d ", comp[i][j]);
        }
        printf("\n");
    }

    // ���һ������
    printf("\n");

    // ��� V2 ��������ͼ���ڽӾ��� (adj �����Ͻ� k x k ����)
    for (int i = 0; i < k; i++) {
        for (int j = 0; j < k; j++) {
            printf("%d ", adj[i][j]);
        }
        printf("\n");
    }

    return 0;
}

