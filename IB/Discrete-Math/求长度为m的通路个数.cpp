#include <stdio.h>
#include <string.h> // For memcpy and memset

int main() {
    // n: �����
    int n;
    scanf("%d", &n);

    // adj: �ڽӾ��� A
    long long adj[15][15];
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            scanf("%lld", &adj[i][j]);
        }
    }

    // m: ͨ·����
    int m;
    scanf("%d", &m);

    // res: �� A ^ m ����
    long long res[15][15];
    // tmp: ��ʱ����
    long long tmp[15][15];
    // sum: ͨ·����
    long long sum = 0;

    /********** Begin **********/
    // Step 1: res = A (length-1 paths = adjacency matrix itself)
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            res[i][j] = adj[i][j];
        }
    }

    // Step 2: multiply res by A for (m-1) times => res becomes A^m
    for (int t = 2; t <= m; t++) {
        // tmp = res * A (matrix multiplication)
        for (int i = 0; i < n; i++) {
            for (int j = 0; j < n; j++) {
                tmp[i][j] = 0;
                for (int k = 0; k < n; k++) {
                    tmp[i][j] += res[i][k] * adj[k][j];
                }
            }
        }
        // copy tmp back to res
        for (int i = 0; i < n; i++) {
            for (int j = 0; j < n; j++) {
                res[i][j] = tmp[i][j];
            }
        }
    }
    /********** End **********/

    // ���� res (�� A^m) ������Ԫ�ص��ܺ�
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            sum += res[i][j];
        }
    }

    // ������յ�ͨ·����
    printf("%lld\n", sum);

    return 0;
}

