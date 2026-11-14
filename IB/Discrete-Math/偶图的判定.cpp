#include <stdio.h>
#include <string.h>  // For memset
#include <stdbool.h> // For bool type

// --- �ڽӱ���������ݽṹ ---
// �߽ṹ��
struct Edge {
    int to;
    int next;
};

// ������
struct Edge edges[200002];
int head[100001]; 
int e_cnt;

// ���ӱߵĺ���
void add(int u, int v) {
    e_cnt++;
    edges[e_cnt].to = v;
    edges[e_cnt].next = head[u];
    head[u] = e_cnt;
}


int main() {
    // n: ������, m: ����
    int n, m;
    scanf("%d %d", &n, &m);

    // color: �洢������ɫ (0:δȾ, 1 / 2:������ɫ)
    int color[100001];
    memset(color, 0, sizeof(color));

    // ��ȡ m ���߲������ڽӱ�
    for (int i = 0; i < m; i++) {
        int u, v;
        scanf("%d %d", &u, &v);
        add(u, v);
        add(v, u);
    }

    // is_bipartite: ����Ƿ�Ϊżͼ
    bool is_bipartite = true;

    /********** Begin **********/
    int queue[100001];
    int front, rear;

    // Check each connected component (graph may be disconnected)
    for (int start = 1; start <= n && is_bipartite; start++) {
        if (color[start] != 0) continue;  // already colored

        // BFS from this uncolored vertex
        front = 0;
        rear = 0;
        color[start] = 1;
        queue[rear++] = start;

        while (front < rear && is_bipartite) {
            int cur = queue[front++];
            // Walk through all neighbors of cur using adjacency list
            for (int e = head[cur]; e != 0; e = edges[e].next) {
                int nxt = edges[e].to;
                if (color[nxt] == 0) {
                    color[nxt] = 3 - color[cur];   // flip: 1->2, 2->1
                    queue[rear++] = nxt;
                } else if (color[nxt] == color[cur]) {
                    is_bipartite = false;           // same color = conflict!
                    break;
                }
            }
        }
    }
    /********** End **********/

    // ���� is_bipartite ��־λ��ֵ������ս��
    if (is_bipartite) {
        printf("YES\n");
    } else {
        printf("NO\n");
    }

    return 0;
}

