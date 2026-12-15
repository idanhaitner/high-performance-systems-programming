#include <omp.h>
#include <string.h>

struct word {
    const char *text;
    int length;
    struct word *next;
};

long measure_words(struct word *head) {
    return 0;
}
