#include <stdio.h>
#include <stdbool.h> // for bool type

int main() {
    // n: �ڵ���
    int n;
    scanf("%d", &n);

    // sum: �洢�����ܺ�
    long long sum = 0;
    // zerodeg: ����Ƿ���ڶ�Ϊ0�Ľڵ�
    bool zerodeg = false;

    // ��ȡ n �������������ܺͣ�������Ƿ��ж�Ϊ0�Ľڵ�
    for (int i = 0; i < n; i++) {
        int deg;
        scanf("%d", &deg);
        if (deg == 0) {
            zerodeg = true;
        }
        sum += deg;
    }

    // can_be_tree: ��������Ƿ���Թ�������Ĭ��Ϊ false
    bool can_be_tree = false;

    /********** Begin **********/
    // Condition 1: sum of degrees must equal 2*(n-1)
    // Condition 2: if n > 1, no node can have degree 0 (isolated)

    if (n == 1) {
        // A tree with 1 node has 0 edges, sum of degrees = 0
        // The only possible degree sequence is {0}
        if (sum == 0) {
            can_be_tree = true;
        }
    } else {
        // n >= 2: two conditions
        if (sum == 2 * (n - 1) && !zerodeg) {
            can_be_tree = true;
        }
    }
    /********** End **********/

    // ���� can_be_tree ��־λ��ֵ������ս��
    if (can_be_tree) {
        printf("YES\n");
    } else {
        printf("NO\n");
    }

    return 0;
}

