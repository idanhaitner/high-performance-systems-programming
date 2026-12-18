int main(void) {
    int got;

    got = occupancy_percent(256, 64, 16384);
    CHECK("worked example", got == 50, "occupancy_percent(256, 64, 16384) should be 50, but it is %d", got);

    got = occupancy_percent(128, 32, 0);
    CHECK("full", got == 100, "occupancy_percent(128, 32, 0) should be 100, but it is %d", got);

    got = occupancy_percent(96, 40, 0);
    CHECK("partial warps", got == 75, "occupancy_percent(96, 40, 0) should be 75: 16 blocks of 3 warps, but it is %d", got);

    got = occupancy_percent(256, 128, 0);
    CHECK("register limited", got == 25, "occupancy_percent(256, 128, 0) should be 25: registers allow 2 blocks, but it is %d", got);

    got = occupancy_percent(128, 16, 49152);
    CHECK("shared limited", got == 6, "occupancy_percent(128, 16, 49152) should be 6: shared memory allows 1 block of 4 warps, but it is %d", got);
    return 0;
}
