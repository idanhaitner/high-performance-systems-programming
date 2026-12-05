static int big_a[1000000], big_b[1000000];

int main(void) {
    int a[10] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
    int b[10] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
    long long d = parallel_dot(a, b, 10, 3);
    CHECK("ten pairs, three threads", d == 55, "1*1 + 1*2 + ... + 1*10 is 55, but you returned %lld", d);

    int c[3] = {2, -3, 4}, e[3] = {5, 6, -7};
    d = parallel_dot(c, e, 3, 1);
    CHECK("one thread", d == -36, "2*5 + (-3)*6 + 4*(-7) is -36, but you returned %lld", d);

    d = parallel_dot(c, e, 3, 8);
    CHECK("more threads than pairs", d == -36, "with 8 threads and 3 pairs the answer is still -36, but you returned %lld", d);

    for (int i = 0; i < 1000000; i++) {
        big_a[i] = 50000;
        big_b[i] = 50000;
    }
    d = parallel_dot(big_a, big_b, 1000000, 7);
    CHECK("big products", d == 2500000000000000LL,
          "a million pairs of 50000 * 50000 add up to 2500000000000000, but you returned %lld", d);
    return 0;
}
