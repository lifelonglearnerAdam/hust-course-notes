#include <stdio.h>
#include <stdbool.h> // for bool type
#include <string.h>  // for memset

// --- ����ʹ�õ�ȫ�ֱ��� ---
// n: ������, m: ����
int n, m;
// adj: �洢����ͼ���ڽӾ���
int adj[1001][1001];
// reach: �洢ͼ�Ĵ��ݱհ����ɴ��Ծ���
int reach[1001][1001];


int main() {
    // ��ȡ������ n �ͱ��� m
    scanf("%d %d", &n, &m);

    // ��ʼ���ڽӾ���
    memset(adj, 0, sizeof(adj));

    // ��ȡ m ���߲�����ڽӾ���
    for (int i = 0; i < m; i++) {
        int u, v;
        scanf("%d %d", &u, &v);
        adj[u][v] = 1;
    }

    // result: �洢���յ���ͨ�Դ��� (0, 1, 2, 3)
    int result = -1;

    /********** Begin **********/
    // Step 1: Initialize reachability matrix from adjacency matrix
    // reach[i][j] = 1 means there is a path from i to j
    for (int i = 1; i <= n; i++) {
        for (int j = 1; j <= n; j++) {
            reach[i][j] = adj[i][j];
        }
        reach[i][i] = 1;  // every vertex can reach itself
    }

    // Step 2: Floyd-Warshall to compute transitive closure
    // If i can reach k AND k can reach j, then i can reach j
    for (int k = 1; k <= n; k++) {
        for (int i = 1; i <= n; i++) {
            if (reach[i][k] == 0) continue;  // skip if i cannot reach k
            for (int j = 1; j <= n; j++) {
                if (reach[k][j]) {
                    reach[i][j] = 1;
                }
            }
        }
    }

    // Step 3: Check strong connectivity (all pairs mutually reachable)
    // Only check j > i because pair (i,j) is the same as (j,i)
    int strong = 1;
    for (int i = 1; i <= n && strong; i++) {
        for (int j = i + 1; j <= n && strong; j++) {
            if (reach[i][j] == 0 || reach[j][i] == 0) {
                strong = 0;
            }
        }
    }

    if (strong) {
        result = 3;
    } else {
        // Step 4: Check unilateral connectivity
        // For each pair, at least one direction must be reachable
        int unilateral = 1;
        for (int i = 1; i <= n && unilateral; i++) {
            for (int j = i + 1; j <= n && unilateral; j++) {
                if (reach[i][j] == 0 && reach[j][i] == 0) {
                    unilateral = 0;
                }
            }
        }

        if (unilateral) {
            result = 2;
        } else {
            // Step 5: Check weak connectivity
            // Treat edges as undirected, BFS from vertex 1
            int visited[1001] = {0};
            int queue[1001];
            int front = 0, rear = 0;

            visited[1] = 1;
            queue[rear++] = 1;

            while (front < rear) {
                int cur = queue[front++];
                for (int next = 1; next <= n; next++) {
                    // undirected: check edge in BOTH directions
                    if ((adj[cur][next] || adj[next][cur]) && visited[next] == 0) {
                        visited[next] = 1;
                        queue[rear++] = next;
                    }
                }
            }

            int weak = 1;
            for (int i = 1; i <= n; i++) {
                if (visited[i] == 0) {
                    weak = 0;
                    break;
                }
            }

            if (weak) {
                result = 1;
            } else {
                result = 0;
            }
        }
    }
    /********** End **********/

    // ������ս��
    printf("%d\n", result);

    return 0;
}

