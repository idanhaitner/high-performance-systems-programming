static int same(const char *got, const char *want) {
    return got != NULL && strcmp(got, want) == 0;
}

int main(void) {
    char *three[] = {"fast", "C", "code"};
    char *got = join_words(3, three);
    CHECK("three words", same(got, "fast C code"), "should return \"fast C code\", but returned \"%s\"", got ? got : "(NULL)");
    free(got);

    char *one[] = {"memory"};
    got = join_words(1, one);
    CHECK("one word", same(got, "memory"), "should return \"memory\", but returned \"%s\"", got ? got : "(NULL)");
    free(got);

    got = join_words(0, NULL);
    CHECK("no words", same(got, ""), "should return \"\", but returned %s%s%s", got ? "\"" : "", got ? got : "NULL", got ? "\"" : "");
    free(got);
    return 0;
}
