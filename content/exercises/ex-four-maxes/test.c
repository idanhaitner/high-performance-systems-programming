int main(void) {
    int a[8] = {3, 9, 1, 4, 8, 2, 7, 5};
    int m = max4(a, 8);
    CHECK("multiple of four", m == 9, "the largest of {3, 9, 1, 4, 8, 2, 7, 5} is 9, but you returned %d", m);

    int b[10] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 42};
    m = max4(b, 10);
    CHECK("numbers left over", m == 42, "the largest of 1 to 9 and then 42 is 42, but you returned %d", m);

    int c[3] = {4, -2, 6};
    m = max4(c, 3);
    CHECK("fewer than four", m == 6, "the largest of {4, -2, 6} is 6, but you returned %d", m);

    int d[5] = {-8, -3, -5, -9, -4};
    m = max4(d, 5);
    CHECK("all negative", m == -3, "the largest of {-8, -3, -5, -9, -4} is -3, but you returned %d", m);
    return 0;
}
