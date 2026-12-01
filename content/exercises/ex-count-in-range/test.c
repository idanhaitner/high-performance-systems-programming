int main(void) {
    int a[6] = {5, 10, 19, 20, 15, 30};
    long got = count_in_range(a, 6, 10, 20);
    CHECK("small example", got == 3, "should return 3, but returned %ld", got);

    int ends[4] = {7, 8, 9, 7};
    got = count_in_range(ends, 4, 7, 9);
    CHECK("ends of the range", got == 3, "7, 8, and 7 are in [7, 9) but 9 is not, so it should return 3, but returned %ld", got);

    static int many[1000];
    long want = 0;
    for (int i = 0; i < 1000; i++) {
        many[i] = (i * 7919) % 501 - 250;
        if (many[i] >= -50 && many[i] < 100) want++;
    }
    got = count_in_range(many, 1000, -50, 100);
    CHECK("many values", got == want, "should return %ld, but returned %ld", want, got);
    return 0;
}
