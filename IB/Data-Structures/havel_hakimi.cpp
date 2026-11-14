#include <stdio.h>
#include <stdlib.h>  // for qsort
#include <stdbool.h> // for bool type

// Comparison function for qsort descending order
int compare_desc(const void *a, const void *b) {
    return (*(int*)b - *(int*)a);
}

int main() {
    // n: current length of the sequence
    int n;
    scanf("%d", &n);

    // deg: stores the degree sequence
    int deg[100], sum = 0;
    for (int i = 0; i < n; i++) {
        scanf("%d", &deg[i]);
        sum += deg[i];
    }
    
    // is_graphic: whether the sequence is graphic, default true
    bool is_graphic = true;

    /********** Begin **********/
    while (1) {
        // Step 1: sort in descending order
        qsort(deg, n, sizeof(int), compare_desc);

        // Step 2: if all zeros, it's graphic
        if (deg[0] == 0) {
            is_graphic = true;
            break;
        }

        // Step 3: if max degree >= remaining count, cannot have enough neighbors
        if (deg[0] >= n) {
            is_graphic = false;
            break;
        }

        int d1 = deg[0];
        // Step 4: subtract 1 from the next d1 degrees
        for (int i = 1; i <= d1; i++) {
            deg[i]--;
            if (deg[i] < 0) {
                is_graphic = false;
                break;
            }
        }
        if (!is_graphic) break;

        // Step 5: remove the first element (shift left)
        for (int i = 0; i < n - 1; i++) {
            deg[i] = deg[i + 1];
        }
        n--;
    }
    /********** End **********/

    if (is_graphic) {
        printf("YES\n");
    } else {
        printf("NO\n");
    }

    return 0;
}
