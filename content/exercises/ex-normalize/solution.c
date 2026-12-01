void normalize(double *v, int n) {
    if (n == 0)
        return;
    double max = v[0];
    for (int i = 1; i < n; i++)
        if (v[i] > max)
            max = v[i];
    for (int i = 0; i < n; i++)
        v[i] = v[i] / max;
}
