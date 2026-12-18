/* Plays the GPU: runs every thread of a grid rounded up to cover the image. */
static void launch(unsigned char *img, int width, int height, int bdx, int bdy) {
    int gx = (width + bdx - 1) / bdx, gy = (height + bdy - 1) / bdy;
    for (int by = gy - 1; by >= 0; by--)
        for (int bx = 0; bx < gx; bx++)
            for (int ty = 0; ty < bdy; ty++)
                for (int tx = bdx - 1; tx >= 0; tx--)
                    invert_thread(bx, by, bdx, bdy, tx, ty, img, width, height);
}

/* Fills a test image and checks it after one launch; 512 guard bytes follow the image. */
static int run_case(int width, int height, int bdx, int bdy, int *bad_x, int *bad_y, int *got, int *want) {
    int size = width * height;
    unsigned char *img = malloc((size_t)size + 512);
    for (int i = 0; i < size; i++) img[i] = (unsigned char)((i * 37 + 11) % 256);
    memset(img + size, 0xAB, 512);
    launch(img, width, height, bdx, bdy);
    int ok = 1;
    for (int i = 0; i < size && ok; i++) {
        int expect = 255 - (i * 37 + 11) % 256;
        if (img[i] != expect) { ok = 0; *bad_x = i % width; *bad_y = i / width; *got = img[i]; *want = expect; }
    }
    for (int i = 0; i < 512 && ok; i++)
        if (img[size + i] != 0xAB) { ok = 0; *bad_x = -1; *bad_y = i; *got = img[size + i]; *want = 0xAB; }
    free(img);
    return ok;
}

int main(void) {
    unsigned char small[3 * 2 + 8] = {10, 20, 30, 40, 50, 60};
    memset(small + 6, 0xAB, 8);
    launch(small, 3, 2, 2, 2);
    unsigned char want_small[6] = {245, 235, 225, 215, 205, 195};
    int guard_ok = 1;
    for (int i = 6; i < 14; i++) if (small[i] != 0xAB) guard_ok = 0;
    CHECK("small image", memcmp(small, want_small, 6) == 0 && guard_ok,
          "img should be {245, 235, 225, 215, 205, 195} with nothing written after it, but it is {%d, %d, %d, %d, %d, %d}%s",
          small[0], small[1], small[2], small[3], small[4], small[5], guard_ok ? "" : " and memory after the image changed");

    int bx, by, got, want;
    int ok = run_case(40, 32, 8, 8, &bx, &by, &got, &want);
    CHECK("every pixel once", ok, "the pixel at column %d, row %d should be %d, but it is %d", bx, by, want, got);

    ok = run_case(38, 25, 16, 16, &bx, &by, &got, &want);
    if (!ok && bx == -1)
        CHECK("edges guarded", 0, "byte %d after the end of the image was changed, so a thread outside the image wrote", by);
    else
        CHECK("edges guarded", ok, "the pixel at column %d, row %d should be %d, but it is %d", bx, by, want, got);
    return 0;
}
