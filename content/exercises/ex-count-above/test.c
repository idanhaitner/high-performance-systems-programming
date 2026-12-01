static int big[1000000];

int main(void) {
    int a[10] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
    int c = count_above(a, 10, 8, 3);
    CHECK("ten numbers, three threads", c == 2, "2 of the numbers 1 to 10 are above 8, but you counted %d", c);

    c = count_above(a, 10, 5, 1);
    CHECK("one thread", c == 5, "5 of the numbers 1 to 10 are above 5, but you counted %d", c);

    int b[3] = {50, -4, 70};
    c = count_above(b, 3, 0, 8);
    CHECK("more threads than numbers", c == 2, "with 8 threads and 3 numbers {50, -4, 70}, 2 are above 0, but you counted %d", c);

    c = count_above(a, 10, 10, 4);
    CHECK("none above", c == 0, "no number from 1 to 10 is above 10, but you counted %d", c);

    for (int i = 0; i < 1000000; i++) big[i] = i % 100;
    c = count_above(big, 1000000, 49, 7);
    CHECK("big array", c == 500000, "half of the million numbers are above 49, so the count is 500000, but you counted %d", c);
    return 0;
}
