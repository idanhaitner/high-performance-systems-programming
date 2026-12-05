#include <pthread.h>

typedef struct {
    int id;
    int count;
    pthread_mutex_t lock;
} Bin;

int move_stock(Bin *from, Bin *to, int qty) {
    return 0;
}
