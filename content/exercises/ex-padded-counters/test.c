int main(void) {
    CHECK("a line of its own", sizeof(struct counter) == 64 && _Alignof(struct counter) == 64,
          "sizeof is %zu and _Alignof is %zu, but both should be 64", sizeof(struct counter), (size_t)_Alignof(struct counter));

    int a[6] = {2, 3, 4, 7, 8, 10};
    struct counter counts[8];
    count_evens(a, 6, 2, counts);
    CHECK("small example", counts[0].value == 2 && counts[1].value == 2,
          "counts[0].value is %ld and counts[1].value is %ld, but both should be 2", counts[0].value, counts[1].value);

    static int many[10000];
    long want[8] = {0};
    for (int i = 0; i < 10000; i++) {
        many[i] = (i * 37) % 101 - 50;
        if (many[i] % 2 == 0) want[i / 1250]++;
    }
    for (int w = 0; w < 8; w++) counts[w].value = 99;
    count_evens(many, 10000, 8, counts);
    int bad = -1;
    for (int w = 0; w < 8; w++)
        if (counts[w].value != want[w] && bad < 0) bad = w;
    CHECK("many values", bad < 0, "counts[%d].value should be %ld, but it is %ld",
          bad, bad < 0 ? 0 : want[bad], bad < 0 ? 0 : counts[bad].value);
    return 0;
}
