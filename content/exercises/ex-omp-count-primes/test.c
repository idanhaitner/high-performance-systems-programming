int main(void) {
    int got = count_primes(20);
    CHECK("small example", got == 8, "should return 8, but returned %d", got);

    got = count_primes(2);
    CHECK("nothing to count", got == 0, "there are no primes below 2, so it should return 0, but returned %d", got);

    got = count_primes(200000);
    CHECK("larger range", got == 17984, "there are 17984 primes below 200000, but it returned %d", got);
    return 0;
}
