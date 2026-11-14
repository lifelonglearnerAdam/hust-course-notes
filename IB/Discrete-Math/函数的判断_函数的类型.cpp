#include <stdio.h>
#include <stdbool.h> // for bool type
#include <string.h>  // for memset

int main() {
    // sizeA: ���� A �Ĵ�С, sizeB: ���� B �Ĵ�С
    int sizeA, sizeB;
    scanf("%d %d", &sizeA, &sizeB);

    // n: ���� f �е���ż����
    int n;
    scanf("%d", &n);

    // u, v: �ֱ�洢 n ����ż�ĵ�һ���͵ڶ���Ԫ��
    int u[100];
    int v[100];
    for (int i = 0; i < n; i++) {
        scanf("%d %d", &u[i], &v[i]);
    }

    // is_injective: ����Ƿ�Ϊ����
    // is_surjective: ����Ƿ�Ϊ����
    bool is_injective = true;
    bool is_surjective = true;

    /********** Begin **********/
    if (n != sizeA) {
        is_injective = false;
        is_surjective = false;
    } else {
        for (int i = 0; i < n; i++) {
            for (int j = i + 1; j < n; j++) {
                if (v[i] == v[j]) {
                    is_injective = false;
                    break;
                }
            }
            if (!is_injective) break;
        }

        bool seen[101] = {false};
        for (int i = 0; i < n; i++) {
            seen[v[i]] = true;
        }
        for (int i = 1; i <= sizeB; i++) {
            if (!seen[i]) {
                is_surjective = false;
                break;
            }
        }
    }
    /********** End **********/

    // ���ݱ�־λ������ս��
    if (is_injective && is_surjective) {
        printf("3\n"); // ˫��
    } else if (is_injective) {
        printf("1\n"); // ������
    } else if (is_surjective) {
        printf("2\n"); // ������
    } else {
        printf("-1\n"); // ������
    }

    return 0;
}

