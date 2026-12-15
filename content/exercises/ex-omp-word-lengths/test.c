int main(void) {
    struct word c = {"M", -1, NULL};
    struct word b = {"line", -1, &c};
    struct word a = {"cache", -1, &b};
    long got = measure_words(&a);
    CHECK("three words", got == 10 && a.length == 5 && b.length == 4 && c.length == 1,
          "should set lengths 5, 4, 1 and return 10, but set %d, %d, %d and returned %ld",
          a.length, b.length, c.length, got);

    got = measure_words(NULL);
    CHECK("empty list", got == 0, "an empty list should return 0, but it returned %ld", got);

    static struct word nodes[2000];
    static const char text[] = "tasks are taken by any free thread";
    long want = 0;
    for (int i = 0; i < 2000; i++) {
        nodes[i].text = text + (i * 7) % (int)sizeof text;
        nodes[i].length = -1;
        nodes[i].next = i + 1 < 2000 ? &nodes[i + 1] : NULL;
        want += (long)strlen(nodes[i].text);
    }
    got = measure_words(&nodes[0]);
    int bad = -1;
    for (int i = 0; i < 2000; i++)
        if (nodes[i].length != (int)strlen(nodes[i].text)) { bad = i; break; }
    char why[120];
    if (bad >= 0)
        snprintf(why, sizeof why, "node %d has length %d, but its text has %d characters",
                 bad, nodes[bad].length, (int)strlen(nodes[bad].text));
    else
        snprintf(why, sizeof why, "should return %ld, but returned %ld", want, got);
    CHECK("long list", bad < 0 && got == want, "%s", why);
    return 0;
}
