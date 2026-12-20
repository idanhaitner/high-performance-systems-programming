#include <stdlib.h>

static int cmp_int(const void *a, const void *b) {
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}

int main(void) {
    int in1[] = {4, 12, 10, 30, 11, 7};
    int out1[6] = {0};
    int got = keep_large(in1, 6, 10, out1);
    qsort(out1, got > 0 && got <= 6 ? got : 0, sizeof(int), cmp_int);
    CHECK("small example", got == 3 && out1[0] == 11 && out1[1] == 12 && out1[2] == 30,
          "should keep 11, 12, and 30 and return 3, but returned %d", got);

    int in2[] = {1, 2, 3};
    int out2[3] = {0};
    got = keep_large(in2, 3, 5, out2);
    CHECK("nothing kept", got == 0, "no value is greater than 5, so it should return 0, but returned %d", got);

    enum { N = 100000 };
    int *in3 = malloc(N * sizeof(int));
    int *out3 = malloc(N * sizeof(int));
    for (int i = 0; i < N; i++) {
        in3[i] = i;
        out3[i] = -1;
    }
    got = keep_large(in3, N, N / 2 - 1, out3);
    int ok = got == N / 2;
    if (ok) {
        qsort(out3, got, sizeof(int), cmp_int);
        for (int k = 0; k < got; k++)
            if (out3[k] != N / 2 + k) { ok = 0; break; }
    }
    CHECK("many values", ok, "should keep each of 50000..99999 exactly once and return 50000, but returned %d", got);
    free(in3);
    free(out3);
    return 0;
}
