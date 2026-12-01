int main(void) {
    int a[5] = {4, 12, 11, 10, 30};
    long got = count_above(a, 5, 2, 10);
    CHECK("small example", got == 3, "should return 3, but returned %ld", got);

    got = count_above(a, 5, 3, 100);
    CHECK("nothing above", got == 0, "no value is above 100, so it should return 0, but returned %ld", got);

    static int many[20000];
    long want = 0;
    for (int i = 0; i < 20000; i++) {
        many[i] = (i * 7919) % 1000;
        if (many[i] > 600) want++;
    }
    got = count_above(many, 20000, 8, 600);
    CHECK("many values", got == want, "should return %ld, but returned %ld", want, got);
    return 0;
}
