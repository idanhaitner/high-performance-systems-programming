int main(void) {
    const char *w3[3] = {"cat", "Apple", "queue"};
    int c3[3] = {-1, -1, -1};
    count_vowels(w3, c3, 3);
    CHECK("three words", c3[0] == 1 && c3[1] == 2 && c3[2] == 4,
          "{\"cat\", \"Apple\", \"queue\"} should give {1, 2, 4}, but it gave {%d, %d, %d}", c3[0], c3[1], c3[2]);

    const char *w1[1] = {"EDUCATION"};
    int c1[1] = {-1};
    count_vowels(w1, c1, 1);
    CHECK("one word", c1[0] == 5, "\"EDUCATION\" has 5 vowels, but you counted %d", c1[0]);

    const char *w0[2] = {"rhythm", ""};
    int c0[2] = {-1, -1};
    count_vowels(w0, c0, 2);
    CHECK("no vowels", c0[0] == 0 && c0[1] == 0, "\"rhythm\" and \"\" have no vowels, but you counted %d and %d", c0[0], c0[1]);

    const char *w8[8] = {"a", "be", "idea", "aeiou", "x", "banana", "AEIOUaeiou", "zoo"};
    int want8[8] = {1, 1, 3, 5, 0, 3, 10, 2};
    int c8[8] = {-1, -1, -1, -1, -1, -1, -1, -1};
    count_vowels(w8, c8, 8);
    int bad = -1;
    for (int i = 0; i < 8; i++)
        if (c8[i] != want8[i]) { bad = i; break; }
    CHECK("eight words", bad < 0, "counts[%d] should be %d, but it is %d", bad, bad < 0 ? 0 : want8[bad], bad < 0 ? 0 : c8[bad]);
    return 0;
}
