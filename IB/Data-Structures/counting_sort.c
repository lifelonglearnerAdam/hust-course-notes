#include <stdio.h>
#include <string.h>

void sort(int a[],int n,int k)
// Sort array a in ascending order using Counting Sort
{
    /********** Begin *********/
    // Counting Sort: O(n+k) time, O(k) space
    int count[k + 1];
    for (int i = 0; i <= k; i++) {
        count[i] = 0;
    }
    
    for (int i = 0; i < n; i++) {
        count[a[i]]++;
    }
    
    int index = 0;
    for (int i = 0; i <= k; i++) {
        while (count[i] > 0) {
            a[index] = i;
            index++;
            count[i]--;
        }
    }
    /********** End **********/
}

int main() {
    int n, k;
    scanf("%d %d", &n, &k);
    
    int a[n];
    for (int i = 0; i < n; i++) {
        scanf("%d", &a[i]);
    }
    
    sort(a, n, k);
    
    for (int i = 0; i < n; i++) {
        printf("%d", a[i]);
        if (i < n - 1) printf(" ");
    }
    printf("\n");
    
    return 0;
}
