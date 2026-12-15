#include <omp.h>

void times_table(int *out, int rows, int cols) {
#pragma omp parallel for collapse(2) num_threads(4)
    for (int r = 0; r < rows; r++)
        for (int c = 0; c < cols; c++)
            out[r * cols + c] = (r + 1) * (c + 1);
}
