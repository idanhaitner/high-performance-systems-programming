static int cmp_int(const void *a, const void *b) {
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}

struct rec { char tag; double score; };

static int cmp_score(const void *a, const void *b) {
    double x = ((const struct rec *)a)->score, y = ((const struct rec *)b)->score;
    return (x > y) - (x < y);
}

static int cmp_double(const void *a, const void *b) {
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

int main(void) {
    int nums[5] = {4, 9, 2, 9, 1};
    int *got = largest(nums, 5, sizeof(int), cmp_int);
    CHECK("ints", got == &nums[1], "should point to nums[1], but points to index %ld", got ? (long)(got - nums) : -1L);

    struct rec recs[4] = {{'a', 2.5}, {'b', 7.0}, {'c', -1.0}, {'d', 6.5}};
    struct rec *r = largest(recs, 4, sizeof(struct rec), cmp_score);
    CHECK("structures", r == &recs[1], "should point to recs[1] (score 7.0), but points to index %ld", r ? (long)(r - recs) : -1L);

    double one = 3.0;
    CHECK("one element", largest(&one, 1, sizeof(double), cmp_double) == &one, "with one element, should return its address");
    return 0;
}
