#include <stdio.h>

int main() {
    // n: ��ϵ f �е���ż����
    int n;
    scanf("%d", &n);

    // u, v: �ֱ�洢 n ����ż�ĵ�һ���͵ڶ���Ԫ��
    int u[100];
    int v[100];
    for (int i = 0; i < n; i++) {
        scanf("%d %d", &u[i], &v[i]);
    }

    // is_function: ��ǹ�ϵ�Ƿ�Ϊ������1 ��ʾ�ǣ�0 ��ʾ��Ĭ��Ϊ�ǡ�
    int is_function = 1;

    /********** Begin **********/
    for (int i = 0; i < n; i++) {
        for (int j = i + 1; j < n; j++) {
            if (u[i] == u[j] && v[i] != v[j]) {
                is_function = 0;
                break;
            }
        }
        if (is_function == 0) break;
    }
    /********** End **********/

    // ���� is_function ��־λ��ֵ������ս��
    if (is_function) {
        printf("YES\n");
    } else {
        printf("NO\n");
    }

    return 0;
}

