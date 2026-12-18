int main(void) {
    int idx[32];
    int got;

    for (int t = 0; t < 32; t++) idx[t] = t;
    got = segments_touched(idx, 32);
    CHECK("coalesced", got == 4, "elements 0 to 31 should touch 4 segments, but the result is %d", got);

    for (int t = 0; t < 32; t++) idx[t] = 8 * t;
    got = segments_touched(idx, 32);
    CHECK("stride 8", got == 32, "elements 0, 8, 16, ... should touch 32 segments, but the result is %d", got);

    for (int t = 0; t < 32; t++) idx[t] = t + 3;
    got = segments_touched(idx, 32);
    CHECK("shifted start", got == 5, "elements 3 to 34 should touch 5 segments, but the result is %d", got);

    for (int t = 0; t < 32; t++) idx[t] = 0;
    got = segments_touched(idx, 32);
    CHECK("same element", got == 1, "32 reads of element 0 should touch 1 segment, but the result is %d", got);

    for (int t = 0; t < 32; t++) idx[t] = 31 - t;
    got = segments_touched(idx, 32);
    CHECK("reversed", got == 4, "elements 31 down to 0 should touch 4 segments, but the result is %d", got);
    return 0;
}
