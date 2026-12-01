long count_in_range(const int *a, int n, int lo, int hi) {
    long count = 0;
    for (int i = 0; i < n; i++)
        count += (a[i] >= lo) & (a[i] < hi);
    return count;
}
