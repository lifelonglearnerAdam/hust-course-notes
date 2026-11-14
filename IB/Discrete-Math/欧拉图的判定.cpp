#include <stdio.h>
#include <string.h>  // For memset
#include <stdbool.h> // For bool type

// ����ʹ�õ�ȫ��/��Ҫ����
// n: ������, m: ����
int n, m;
// ins: �洢ÿ����������
// out: �洢ÿ������ĳ���
int ins[100001];
int out[100001];



int main() {
    // ��ȡ������ n �ͱ��� m
    scanf("%d %d", &n, &m);

    // ��ȡ m ���߲�����ÿ������ĳ��Ⱥ����
    for (int i = 0; i < m; i++) {
        int u, v;
        scanf("%d %d", &u, &v);
        out[u]++;
        ins[v]++;
    }

    // result: �洢���ս�� (0, 1, or 2)
    int result = 0;

    /********** Begin **********/
    // Trivial graph with no edges is an Euler graph
    if (m == 0) {
        result = 2;
    } else {
        int start = 0;  // out[v] == ins[v] + 1  (more out than in => start point)
        int end = 0;    // ins[v] == out[v] + 1  (more in than out => end point)
        int valid = 1;  // 1 = still possible, 0 = impossible

        for (int v = 1; v <= n; v++) {
            int diff = out[v] - ins[v];
            if (diff == 1) {
                start++;
            } else if (diff == -1) {
                end++;
            } else if (diff != 0) {
                // |diff| >= 2 => impossible to have Euler trail/circuit
                valid = 0;
                break;
            }
        }

        if (!valid) {
            result = 0;
        } else if (start == 0 && end == 0) {
            // All vertices have out == in => Euler circuit
            result = 2;
        } else if (start == 1 && end == 1) {
            // Exactly one start and one end => Euler path
            result = 1;
        } else {
            result = 0;
        }
    }
    /********** End **********/

    // ������ս��
    printf("%d\n", result);

    return 0;
}

