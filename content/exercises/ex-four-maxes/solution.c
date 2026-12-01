int max4(const int *a, int n) {
    int m0 = a[0], m1 = a[0], m2 = a[0], m3 = a[0];
    int i = 0;
    for (; i + 3 < n; i += 4) {
        m0 = a[i] > m0 ? a[i] : m0;
        m1 = a[i + 1] > m1 ? a[i + 1] : m1;
        m2 = a[i + 2] > m2 ? a[i + 2] : m2;
        m3 = a[i + 3] > m3 ? a[i + 3] : m3;
    }
    for (; i < n; i++)
        m0 = a[i] > m0 ? a[i] : m0;
    int x = m0 > m1 ? m0 : m1;
    int y = m2 > m3 ? m2 : m3;
    return x > y ? x : y;
}
