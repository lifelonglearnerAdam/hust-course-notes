#include <stdio.h>
#include <math.h> // For pow function, or can use bit shift (1 << n)

int main() {
    // n: ���� An �Ĵ�С
    int n;
    scanf("%d", &n);

    // set_A: �洢���� An �� n ��Ԫ��
    int set_A[12];
    for (int i = 0; i < n; i++) {
        scanf("%d", &set_A[i]);
    }

    /********** Begin **********/
    // �ڴ������д���Ĵ���
    // 1. ѭ�� 2 ^ n �Σ�ÿ��ѭ������ P(An) ��һ���Ӽ��� Bn ��һ�� 01 �ַ�����
    //    ���ѭ������ i �� 0 �� 2 ^ n - 1��i �� n λ�����Ʊ�ʾ�Ͷ�Ӧһ�� 01 �ַ�����
    // 2. ����ÿһ�� i, �����Ӧ�Ĵ�
    //��������2^n���Ӽ�
    for (int i = 0 ;  i < (1 << n) ; ++i) {
        //����Ӽ�����
        printf("{");
        int first = 1; //���ڿ��ƶ���
        for (int j = 0 ; j < n ; ++j) {
            if ((i >> (n - 1 - j)) & 1) { //��jλ��1��˵��set_A[j]���Ӽ���
                if (!first) printf(",");
                printf("%d", set_A[j]);
                first = 0;
            }
        }
        printf("}->");
        //���01�ַ�������
        for (int j = n - 1; j >= 0; j--) {
            printf("%d", (i >> j) & 1);
        }
        printf("\n");
    }
    
    
    
    /********** End **********/

    return 0;
}

