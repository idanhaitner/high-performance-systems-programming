int main(void) {
    const char *words[4] = {"cache", "line", "M", ""};
    long got = total_length(words, 4, 2);
    CHECK("small example", got == 10, "should return 10, but returned %ld", got);

    const char *empty[5] = {"", "", "", "", ""};
    got = total_length(empty, 5, 3);
    CHECK("only empty words", got == 0, "every word is empty, so it should return 0, but returned %ld", got);

    static const char *many[5000];
    static const char text[] = "the quick line moves between the cores!!";
    long want = 0;
    for (int i = 0; i < 5000; i++) {
        many[i] = text + (i * 13) % 41;
        want += (long)strlen(many[i]);
    }
    got = total_length(many, 5000, 8);
    CHECK("many words", got == want, "should return %ld, but returned %ld", want, got);
    return 0;
}
