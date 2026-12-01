static void times_two(int *x, void *ctx) {
    (void)ctx;
    *x *= 2;
}

int main(void) {
    int a[4] = {-5, 3, 12, 10};
    struct range r = {0, 10};
    apply(a, 4, clamp, &r);
    CHECK("clamp", a[0] == 0 && a[1] == 3 && a[2] == 10 && a[3] == 10,
          "should be {0, 3, 10, 10}, but is {%d, %d, %d, %d}", a[0], a[1], a[2], a[3]);

    int b[3] = {1, 50, 99};
    r.lo = 20; r.hi = 60;
    apply(b, 3, clamp, &r);
    r.lo = 0; r.hi = 30;
    apply(b, 3, clamp, &r);
    CHECK("context read each time", b[0] == 20 && b[1] == 30 && b[2] == 30,
          "should be {20, 30, 30}, but is {%d, %d, %d}", b[0], b[1], b[2]);

    int c[3] = {1, 2, 3};
    apply(c, 3, times_two, NULL);
    CHECK("another callback", c[0] == 2 && c[1] == 4 && c[2] == 6,
          "should be {2, 4, 6}, but is {%d, %d, %d}", c[0], c[1], c[2]);
    return 0;
}
