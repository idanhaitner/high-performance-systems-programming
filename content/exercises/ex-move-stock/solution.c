#include <pthread.h>

typedef struct {
    int id;
    int count;
    pthread_mutex_t lock;
} Bin;

int move_stock(Bin *from, Bin *to, int qty) {
    if (from == to)
        return 0;
    Bin *first = from->id < to->id ? from : to;
    Bin *second = from->id < to->id ? to : from;
    pthread_mutex_lock(&first->lock);
    pthread_mutex_lock(&second->lock);
    int ok = from->count >= qty;
    if (ok) {
        from->count -= qty;
        to->count += qty;
    }
    pthread_mutex_unlock(&second->lock);
    pthread_mutex_unlock(&first->lock);
    return ok;
}
