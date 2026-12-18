int blocks_for(int n, int threads) {
    return (n + threads - 1) / threads;
}

void saxpy_thread(int block, int block_dim, int thread, float a, const float *x, float *y, int n) {
    int i = block * block_dim + thread;
    if (i < n)
        y[i] = a * x[i] + y[i];
}
