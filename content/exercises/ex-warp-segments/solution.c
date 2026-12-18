int segments_touched(const int *index, int lanes) {
    int count = 0;
    for (int t = 0; t < lanes; t++) {
        int seg = index[t] * 4 / 32;
        int seen = 0;
        for (int u = 0; u < t; u++)
            if (index[u] * 4 / 32 == seg) {
                seen = 1;
                break;
            }
        if (!seen)
            count++;
    }
    return count;
}
