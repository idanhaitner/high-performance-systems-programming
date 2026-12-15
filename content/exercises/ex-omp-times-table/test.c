int main(void) {
    int small[6] = {0};
    times_table(small, 2, 3);
    int want_small[6] = {1, 2, 3, 2, 4, 6};
    CHECK("small table", memcmp(small, want_small, sizeof small) == 0,
          "out should be {1, 2, 3, 2, 4, 6}, but it is {%d, %d, %d, %d, %d, %d}",
          small[0], small[1], small[2], small[3], small[4], small[5]);

    int row[8] = {0};
    times_table(row, 1, 8);
    int ok = 1, bad = 0;
    for (int c = 0; c < 8; c++)
        if (row[c] != c + 1) { ok = 0; bad = c; break; }
    CHECK("one row", ok, "out[%d] should be %d, but it is %d", bad, bad + 1, row[bad]);

    static int tall[600];
    times_table(tall, 300, 2);
    ok = 1;
    int br = 0, bc = 0;
    for (int r = 0; r < 300 && ok; r++)
        for (int c = 0; c < 2; c++)
            if (tall[r * 2 + c] != (r + 1) * (c + 1)) { ok = 0; br = r; bc = c; break; }
    CHECK("tall table", ok, "the cell in row %d, column %d should be %d, but it is %d",
          br, bc, (br + 1) * (bc + 1), tall[br * 2 + bc]);
    return 0;
}
