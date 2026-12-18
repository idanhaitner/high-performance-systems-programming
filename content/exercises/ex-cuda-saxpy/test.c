/* Plays the GPU for n elements; x and y have room for 300 guard floats after their end. */
static int run(int n, int threads, int *blocks, int *bad, float *got, float *want) {
    float *x = calloc((size_t)(n + 300), sizeof(float)); /* room for reads past the end */
    float *y = malloc(sizeof(float) * (size_t)(n + 300));
    for (int i = 0; i < n; i++) { x[i] = (float)(i % 50); y[i] = 1.0f; }
    for (int i = n; i < n + 300; i++) { x[i] = 1.0f; y[i] = -7.0f; }
    *blocks = blocks_for(n, threads);
    if (*blocks >= 0 && *blocks <= n / threads + 2)
        for (int b = *blocks - 1; b >= 0; b--)
            for (int t = 0; t < threads; t++)
                saxpy_thread(b, threads, t, 3.0f, x, y, n);
    int ok = 1;
    *bad = -1;
    for (int i = 0; i < n + 300 && ok; i++) {
        float expect = i < n ? 3.0f * (float)(i % 50) + 1.0f : -7.0f;
        if (y[i] != expect) { ok = 0; *bad = i; *got = y[i]; *want = expect; }
    }
    free(x);
    free(y);
    return ok;
}

int main(void) {
    int blocks, bad;
    float got = 0, want = 0;

    int ok = run(512, 128, &blocks, &bad, &got, &want);
    CHECK("exact fit", ok && blocks == 4,
          blocks != 4 ? "blocks_for(512, 128) should be 4, but it is %d" : "y[%d] should be %g, but it is %g",
          blocks != 4 ? blocks : bad, (double)want, (double)got);

    ok = run(1000, 256, &blocks, &bad, &got, &want);
    int rounds = blocks == 4 && (ok || bad >= 1000);
    CHECK("rounds up", rounds,
          blocks != 4 ? "blocks_for(1000, 256) should be 4, but it is %d" : "y[%d] should be %g, but it is %g",
          blocks != 4 ? blocks : bad, (double)want, (double)got);

    CHECK("guard", ok,
          bad >= 1000 ? "y[%d] is past the end of the array but was changed to %g" : "y[%d] should be %g, but it is %g",
          bad, bad >= 1000 ? (double)got : (double)want, (double)got);

    ok = run(5, 256, &blocks, &bad, &got, &want);
    CHECK("smaller than a block", ok && blocks == 1,
          blocks != 1 ? "blocks_for(5, 256) should be 1, but it is %d" : "y[%d] is wrong: %g",
          blocks != 1 ? blocks : bad, (double)got);
    return 0;
}
