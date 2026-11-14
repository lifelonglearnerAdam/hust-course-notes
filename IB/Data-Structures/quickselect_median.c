#include <stdio.h>

int MidValue(int a[],int n)
// Find the median of array a using QuickSelect
{
    /********** Begin *********/
    // QuickSelect algorithm with Lomuto partition, O(n) average
    int left = 0, right = n - 1;
    int target = (n - 1) / 2;  // lower median index (0-indexed)
    
    while (left < right) {
        // ===== Lomuto Partition =====
        // pick the last element as pivot
        int pivot = a[right];
        int i = left - 1;  // i points to the last element <= pivot
        
        // scan left to right, push elements <= pivot to the left side
        for (int j = left; j < right; j++) {
            if (a[j] <= pivot) {
                i++;
                int t = a[i]; a[i] = a[j]; a[j] = t;
            }
        }
        // place pivot at its correct position (i+1)
        i++;
        int t = a[i]; a[i] = a[right]; a[right] = t;
        int pos = i;  // pivot's final position
        // ===== Partition End =====
        
        if (pos == target) {
            return a[pos];        // hit target, return directly
        } else if (pos < target) {
            left = pos + 1;       // target in right half
        } else {
            right = pos - 1;      // target in left half
        }
    }
    return a[left];
    /********** End **********/
}

int main() {
    int n;
    scanf("%d", &n);
    
    int a[n];
    for (int i = 0; i < n; i++) {
        scanf("%d", &a[i]);
    }
    
    int median = MidValue(a, n);
    printf("%d\n", median);
    
    return 0;
}
