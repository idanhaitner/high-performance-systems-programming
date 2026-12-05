int main(void) {
    Pixel p[3] = {{10, 20, 30, 255}, {40, 50, 60, 128}, {70, 80, 90, 0}};
    unsigned char r[4] = {1, 1, 1, 1}, g[4] = {1, 1, 1, 1}, b[4] = {1, 1, 1, 1}, a[4] = {1, 1, 1, 1};
    split_pixels(p, 3, r, g, b, a);
    CHECK("planes filled",
          r[0] == 10 && r[1] == 40 && r[2] == 70 && g[0] == 20 && g[1] == 50 && g[2] == 80 &&
          b[0] == 30 && b[1] == 60 && b[2] == 90 && a[0] == 255 && a[1] == 128 && a[2] == 0,
          "r should be {10, 40, 70}, g {20, 50, 80}, b {30, 60, 90}, a {255, 128, 0}, but r is {%d, %d, %d} and a is {%d, %d, %d}",
          r[0], r[1], r[2], a[0], a[1], a[2]);

    Pixel q[3] = {{200, 0, 0, 0}, {200, 1, 2, 3}, {200, 9, 9, 9}};
    unsigned char r2[3], g2[3], b2[3], a2[3];
    long total = split_pixels(q, 3, r2, g2, b2, a2);
    CHECK("red total over 255", total == 600, "three pixels with red 200 should give a red total of 600, but you returned %ld", total);

    CHECK("nothing extra", r[3] == 1 && g[3] == 1 && b[3] == 1 && a[3] == 1,
          "only the first 3 places of each plane should change, but place 3 now holds r %d, g %d, b %d, a %d", r[3], g[3], b[3], a[3]);
    return 0;
}
