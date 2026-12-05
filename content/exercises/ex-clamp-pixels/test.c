static int same(const uint8_t *out, const uint8_t *want, size_t n) {
    for (size_t i = 0; i < n; i++)
        if (out[i] != want[i]) return 0;
    return 1;
}

int main(void) {
    int a[3] = {0, 17, 255};
    uint8_t oa[3] = {9, 9, 9};
    uint8_t wa[3] = {0, 17, 255};
    clamp_pixels(a, oa, 3);
    CHECK("inside the range", same(oa, wa, 3), "{0, 17, 255} should stay {0, 17, 255}, but it is {%d, %d, %d}", oa[0], oa[1], oa[2]);

    int b[2] = {-1, -300};
    uint8_t ob[2] = {9, 9};
    uint8_t wb[2] = {0, 0};
    clamp_pixels(b, ob, 2);
    CHECK("below zero", same(ob, wb, 2), "{-1, -300} should become {0, 0}, but it is {%d, %d}", ob[0], ob[1]);

    int c[2] = {256, 1000};
    uint8_t oc[2] = {9, 9};
    uint8_t wc[2] = {255, 255};
    clamp_pixels(c, oc, 2);
    CHECK("above 255", same(oc, wc, 2), "{256, 1000} should become {255, 255}, but it is {%d, %d}", oc[0], oc[1]);

    int d[4] = {-5, 128, 999, 255};
    uint8_t od[4] = {9, 9, 9, 9};
    uint8_t wd[4] = {0, 128, 255, 255};
    clamp_pixels(d, od, 4);
    CHECK("mixed", same(od, wd, 4), "{-5, 128, 999, 255} should become {0, 128, 255, 255}, but it is {%d, %d, %d, %d}", od[0], od[1], od[2], od[3]);
    return 0;
}
