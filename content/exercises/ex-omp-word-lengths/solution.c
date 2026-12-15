#include <omp.h>
#include <string.h>

struct word {
    const char *text;
    int length;
    struct word *next;
};

long measure_words(struct word *head) {
    long total = 0;
#pragma omp parallel num_threads(4)
    {
#pragma omp single
        {
            for (struct word *p = head; p != NULL; p = p->next) {
#pragma omp task firstprivate(p)
                p->length = (int)strlen(p->text);
            }
#pragma omp taskwait
            for (struct word *p = head; p != NULL; p = p->next)
                total += p->length;
        }
    }
    return total;
}
