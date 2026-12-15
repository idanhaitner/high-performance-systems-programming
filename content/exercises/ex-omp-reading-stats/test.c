static int close_to(double a, double b, double tol) { return a - b < tol && b - a < tol; }

int main(void) {
    double v[5] = {4.0, -2.5, 7.0, 3.0, 9.5};
    unsigned char ok5[5] = {1, 1, 0, 1, 0};
    struct stats s = reading_stats(v, ok5, 5);
    CHECK("small example", s.count == 3 && close_to(s.sum, 4.5, 1e-9) && s.lo == -2.5 && s.hi == 4.0,
          "should give count 3, sum 4.5, lo -2.5, hi 4.0, but gave count %ld, sum %g, lo %g, hi %g",
          s.count, s.sum, s.lo, s.hi);

    unsigned char none[5] = {0, 0, 0, 0, 0};
    s = reading_stats(v, none, 5);
    CHECK("none valid", s.count == 0 && s.sum == 0.0 && s.lo == DBL_MAX && s.hi == -DBL_MAX,
          "with no valid reading it should give count 0, sum 0, lo DBL_MAX, hi -DBL_MAX, but gave count %ld, sum %g, lo %g, hi %g",
          s.count, s.sum, s.lo, s.hi);

    static double big[10000];
    static unsigned char flags[10000];
    long want_count = 0;
    double want_sum = 0.0, want_lo = DBL_MAX, want_hi = -DBL_MAX;
    for (int i = 0; i < 10000; i++) {
        big[i] = ((i * 37) % 1001) / 10.0 - 50.0;
        flags[i] = (i % 3 != 2);
        if (flags[i]) {
            want_count++;
            want_sum += big[i];
            if (big[i] < want_lo) want_lo = big[i];
            if (big[i] > want_hi) want_hi = big[i];
        }
    }
    s = reading_stats(big, flags, 10000);
    CHECK("many readings",
          s.count == want_count && close_to(s.sum, want_sum, 1e-6) && s.lo == want_lo && s.hi == want_hi,
          "should give count %ld, sum %.2f, lo %g, hi %g, but gave count %ld, sum %.2f, lo %g, hi %g",
          want_count, want_sum, want_lo, want_hi, s.count, s.sum, s.lo, s.hi);
    return 0;
}
