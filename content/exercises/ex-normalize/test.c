int main(void) {
    double a[4] = {2, 8, 4, 6};
    normalize(a, 4);
    CHECK("largest in the middle", a[0] == 0.25 && a[1] == 1 && a[2] == 0.5 && a[3] == 0.75,
          "{2, 8, 4, 6} should become {0.25, 1, 0.5, 0.75}, but it is {%g, %g, %g, %g}", a[0], a[1], a[2], a[3]);

    double b[3] = {10, 5, 1};
    normalize(b, 3);
    CHECK("largest first", b[0] == 1 && b[1] == 0.5 && b[2] == 0.1,
          "{10, 5, 1} should become {1, 0.5, 0.1}, but it is {%g, %g, %g}", b[0], b[1], b[2]);

    double c[1] = {7};
    normalize(c, 1);
    CHECK("one value", c[0] == 1, "{7} should become {1}, but it is {%g}", c[0]);

    double d[1] = {3};
    normalize(d, 0);
    CHECK("empty array", d[0] == 3, "with n = 0 nothing should change, but the value after the array became %g", d[0]);
    return 0;
}
