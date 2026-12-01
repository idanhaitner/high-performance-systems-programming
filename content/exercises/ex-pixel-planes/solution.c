typedef struct {
    unsigned char r, g, b, a;
} Pixel;

long split_pixels(const Pixel *p, int n, unsigned char *r, unsigned char *g, unsigned char *b,
                  unsigned char *a) {
    for (int i = 0; i < n; i++) {
        r[i] = p[i].r;
        g[i] = p[i].g;
        b[i] = p[i].b;
        a[i] = p[i].a;
    }
    long total = 0;
    for (int i = 0; i < n; i++)
        total += r[i];
    return total;
}
