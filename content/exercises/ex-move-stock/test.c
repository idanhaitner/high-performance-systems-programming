static Bin bin_a = {1, 1000, PTHREAD_MUTEX_INITIALIZER};
static Bin bin_b = {2, 1000, PTHREAD_MUTEX_INITIALIZER};
static int moved_ab = 0, moved_ba = 0;

static void *a_to_b(void *arg) {
    for (int i = 0; i < 20000; i++) moved_ab += move_stock(&bin_a, &bin_b, 3);
    return arg;
}

static void *b_to_a(void *arg) {
    for (int i = 0; i < 20000; i++) moved_ba += move_stock(&bin_b, &bin_a, 2);
    return arg;
}

static Bin src = {3, 200000, PTHREAD_MUTEX_INITIALIZER};
static Bin shelf = {4, 0, PTHREAD_MUTEX_INITIALIZER};
static Bin out1 = {5, 0, PTHREAD_MUTEX_INITIALIZER};
static Bin out2 = {6, 0, PTHREAD_MUTEX_INITIALIZER};
static int went_negative = 0;

static void *fill(void *arg) {
    for (int i = 0; i < 200000; i++) move_stock(&src, &shelf, 1);
    return arg;
}

static void *take(void *arg) {
    Bin *to = arg;
    for (int i = 0; i < 400000; i++) {
        if (move_stock(&shelf, to, 1)) {
            pthread_mutex_lock(&shelf.lock);
            if (shelf.count < 0) went_negative = 1;
            pthread_mutex_unlock(&shelf.lock);
        }
    }
    return NULL;
}

int main(void) {
    Bin x = {1, 10, PTHREAD_MUTEX_INITIALIZER};
    Bin y = {2, 5, PTHREAD_MUTEX_INITIALIZER};
    int r = move_stock(&x, &y, 4);
    CHECK("one move", r == 1 && x.count == 6 && y.count == 9,
          "moving 4 from x (10) to y (5) should return 1 and leave 6 and 9, but it returned %d and left %d and %d", r, x.count, y.count);

    r = move_stock(&y, &x, 9);
    CHECK("the other direction", r == 1 && x.count == 15 && y.count == 0,
          "moving 9 from y back to x should return 1 and leave x 15 and y 0, but it returned %d and left %d and %d", r, x.count, y.count);

    r = move_stock(&y, &x, 1);
    CHECK("not enough stock", r == 0 && x.count == 15 && y.count == 0,
          "y is empty, so moving 1 should return 0 and change nothing, but it returned %d and left x %d and y %d", r, x.count, y.count);

    pthread_t t1, t2;
    pthread_create(&t1, NULL, a_to_b, NULL);
    pthread_create(&t2, NULL, b_to_a, NULL);
    pthread_join(t1, NULL);
    pthread_join(t2, NULL);
    int want_a = 1000 - 3 * moved_ab + 2 * moved_ba;
    CHECK("two threads at once", bin_a.count + bin_b.count == 2000 && bin_a.count >= 0 && bin_b.count >= 0 && bin_a.count == want_a,
          "after both threads, the bins should still hold 2000 items in all, none negative, but they hold %d and %d", bin_a.count, bin_b.count);

    pthread_t f, c1, c2;
    pthread_create(&f, NULL, fill, NULL);
    pthread_create(&c1, NULL, take, &out1);
    pthread_create(&c2, NULL, take, &out2);
    pthread_join(f, NULL);
    pthread_join(c1, NULL);
    pthread_join(c2, NULL);
    CHECK("check while locked", !went_negative && src.count + shelf.count + out1.count + out2.count == 200000,
          "the shelf went below 0 items: two threads both saw 1 item and both took it. Check the count after taking the locks, not before");

    Bin z = {7, 7, PTHREAD_MUTEX_INITIALIZER};
    r = move_stock(&z, &z, 2);
    CHECK("same bin", r == 0 && z.count == 7,
          "moving stock from a bin to itself should return 0 and leave 7, but it returned %d and left %d", r, z.count);
    return 0;
}
