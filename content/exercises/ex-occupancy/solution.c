int occupancy_percent(int threads, int regs, int shared) {
    int warps = (threads + 31) / 32;
    int blocks = 16;
    int by_threads = 2048 / threads;
    int by_warps = 64 / warps;
    int by_regs = 65536 / (threads * regs);
    if (by_threads < blocks)
        blocks = by_threads;
    if (by_warps < blocks)
        blocks = by_warps;
    if (by_regs < blocks)
        blocks = by_regs;
    if (shared > 0 && 65536 / shared < blocks)
        blocks = 65536 / shared;
    return blocks * warps * 100 / 64;
}
