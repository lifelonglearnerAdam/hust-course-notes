#include <stdio.h>
#include <string.h> // For memset

int main() {
    // n: ͼ�Ķ�����, m: ͼ�ı���
    int n, m;
    scanf("%d %d", &n, &m);

    // adj: �洢 n x n ���ڽӾ���
    int adj[50][50];
    // ����������Ԫ�س�ʼ��Ϊ 0
    memset(adj, 0, sizeof(adj));

    /********** Begin **********/
    // Read m directed edges one by one
    // For each edge (u -> v), mark adj[u-1][v-1] = 1
    // (subtract 1 because vertex numbers start at 1, array indices start at 0)

    for (int k = 0; k < m; k++) {         // loop m times, once per edge
        int u, v;
        scanf("%d %d", &u, &v);           // read "from u" and "to v"
        adj[u - 1][v - 1] = 1;            // mark the edge in the matrix
    }
    /********** End **********/

    // ������յ� n x n �ڽӾ���
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            printf("%d ", adj[i][j]);
        }
        printf("\n");
    }

    return 0;
}

