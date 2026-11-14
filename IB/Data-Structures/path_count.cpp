#include <stdio.h>
#include <string.h> // for memcpy, memset

int main() {
    int n;
    scanf("%d", &n);

    // Adjacency matrix A: adj[i][j] = 1 means there is an edge i->j (length 1)
    long long adj[15][15];
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            scanf("%lld", &adj[i][j]);
        }
    }

    int m;
    scanf("%d", &m);

    long long res[15][15];  // final result: A^m
    long long tmp[15][15];  // temporary matrix
    long long sum = 0;

    /********** Begin **********/

    // Initialize res as A^1 = adj
    // adj[i][j] is the count of length-1 paths from i to j
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            res[i][j] = adj[i][j];
        }
    }

    // Multiply (m-1) more times by A to get A^m
    // Each multiplication: res = res * adj
    for (int t = 1; t < m; t++) {

        // Triple loop for matrix multiplication: tmp = res * adj
        for (int i = 0; i < n; i++) {
            for (int j = 0; j < n; j++) {
                tmp[i][j] = 0;
                // Enumerate intermediate node k:
                // "path i->j" = "i goes to some k" + "k takes one step to j"
                for (int k = 0; k < n; k++) {
                    tmp[i][j] += res[i][k] * adj[k][j];
                }
            }
        }

        // Copy new result tmp back to res
        for (int i = 0; i < n; i++) {
            for (int j = 0; j < n; j++) {
                res[i][j] = tmp[i][j];
            }
        }
    }

    /********** End **********/

    // Sum of all elements in A^m = total number of length-m paths
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            sum += res[i][j];
        }
    }

    printf("%lld\n", sum);

    return 0;
}
