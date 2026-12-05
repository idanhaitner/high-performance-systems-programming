int main(void) {
    CHECK("a line of its own", sizeof(struct span) == 64 && _Alignof(struct span) == 64,
          "sizeof is %zu and _Alignof is %zu, but both should be 64", sizeof(struct span), (size_t)_Alignof(struct span));

    int a[6] = {5, -2, 9, 4, 4, 1};
    struct span spans[8];
    find_spans(a, 6, 2, spans);
    CHECK("small example", spans[0].lo == -2 && spans[0].hi == 9 && spans[1].lo == 1 && spans[1].hi == 4,
          "got lo %d, hi %d for thread 0 and lo %d, hi %d for thread 1, but they should be -2, 9 and 1, 4",
          spans[0].lo, spans[0].hi, spans[1].lo, spans[1].hi);

    int b[5] = {-3, -8, -1, -8, -5};
    spans[0].lo = 0;
    spans[0].hi = 0;
    find_spans(b, 5, 1, spans);
    CHECK("one thread", spans[0].lo == -8 && spans[0].hi == -1,
          "lo is %d and hi is %d, but they should be -8 and -1", spans[0].lo, spans[0].hi);

    static int many[10000];
    int lo[8], hi[8];
    for (int i = 0; i < 10000; i++) {
        many[i] = (i * 7919) % 2001 - 1000;
        int w = i / 1250;
        if (i % 1250 == 0 || many[i] < lo[w]) lo[w] = many[i];
        if (i % 1250 == 0 || many[i] > hi[w]) hi[w] = many[i];
    }
    for (int w = 0; w < 8; w++) {
        spans[w].lo = 5000;
        spans[w].hi = -5000;
    }
    find_spans(many, 10000, 8, spans);
    int bad = -1;
    for (int w = 0; w < 8; w++)
        if ((spans[w].lo != lo[w] || spans[w].hi != hi[w]) && bad < 0) bad = w;
    CHECK("many values", bad < 0, "thread %d should find lo %d and hi %d, but found lo %d and hi %d",
          bad, bad < 0 ? 0 : lo[bad], bad < 0 ? 0 : hi[bad],
          bad < 0 ? 0 : spans[bad].lo, bad < 0 ? 0 : spans[bad].hi);
    return 0;
}
