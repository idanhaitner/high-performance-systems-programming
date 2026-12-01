#include <stdlib.h>
#include <string.h>

char *join_words(int count, char *words[]) {
    size_t total = 1;
    for (int i = 0; i < count; i++)
        total += strlen(words[i]) + (i > 0);
    char *out = malloc(total);
    if (out == NULL)
        return NULL;
    out[0] = '\0';
    for (int i = 0; i < count; i++) {
        if (i > 0)
            strcat(out, " ");
        strcat(out, words[i]);
    }
    return out;
}
