#include <stdlib.h>

struct student {
    char name[16];
    int score;
};

struct student *passing(const struct student *all, int n, int pass, int *found) {
    int count = 0;
    for (int i = 0; i < n; i++)
        if (all[i].score >= pass)
            count++;
    *found = count;
    if (count == 0)
        return NULL;
    struct student *out = malloc(count * sizeof(struct student));
    if (out == NULL) {
        *found = 0;
        return NULL;
    }
    int k = 0;
    for (int i = 0; i < n; i++)
        if (all[i].score >= pass)
            out[k++] = all[i];
    return out;
}
