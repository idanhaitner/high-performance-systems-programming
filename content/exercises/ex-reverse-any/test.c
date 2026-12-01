struct trio { int a, b, c; };

int main(void) {
    int a[5] = {1, 2, 3, 4, 5};
    reverse(a, 5, sizeof(int));
    CHECK("ints", a[0] == 5 && a[1] == 4 && a[2] == 3 && a[3] == 2 && a[4] == 1,
          "should be {5, 4, 3, 2, 1}, but is {%d, %d, %d, %d, %d}", a[0], a[1], a[2], a[3], a[4]);

    struct trio t[4] = {{1, 2, 3}, {4, 5, 6}, {7, 8, 9}, {10, 11, 12}};
    reverse(t, 4, sizeof(struct trio));
    int ok = t[0].a == 10 && t[0].c == 12 && t[1].a == 7 && t[1].b == 8 && t[2].a == 4 && t[3].a == 1 && t[3].c == 3;
    CHECK("structures", ok, "the first structure should now be {10, 11, 12}, but it is {%d, %d, %d}", t[0].a, t[0].b, t[0].c);

    double one[1] = {2.5};
    reverse(one, 1, sizeof(double));
    reverse(NULL, 0, sizeof(double));
    CHECK("empty and single", one[0] == 2.5, "one element should stay 2.5, but became %g", one[0]);
    return 0;
}
