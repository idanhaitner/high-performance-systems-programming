void invert_thread(int bx, int by, int bdx, int bdy, int tx, int ty, unsigned char *img, int width,
                   int height) {
    int x = bx * bdx + tx;
    int y = by * bdy + ty;
    if (x < width && y < height)
        img[y * width + x] = (unsigned char)(255 - img[y * width + x]);
}
