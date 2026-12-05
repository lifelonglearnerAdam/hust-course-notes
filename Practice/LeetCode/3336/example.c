#include <stdio.h>
#include <stdlib.h>

int subsequencePairCount(int *nums, int numsSize);

int main(int argc, char **argv) {
    int values[200];
    if (argc < 2 || argc > 201) {
        fprintf(stderr, "Usage: %s NUMBER... (1 to 200 positive integers, each <= 200)\n", argv[0]);
        return 1;
    }
    for (int i = 1; i < argc; ++i) {
        char *end;
        long n = strtol(argv[i], &end, 10);
        if (end == argv[i] || *end != '\0' || n < 1 || n > 200) {
            fputs("Each argument must be an integer from 1 to 200\n", stderr);
            return 1;
        }
        values[i-1] = (int)n;
    }
    printf("%d\n", subsequencePairCount(values, argc-1));
    return 0;
}
