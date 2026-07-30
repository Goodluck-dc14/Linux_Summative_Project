#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>

#define QUEUE_CAPACITY 5
#define TOTAL_ORDERS 20

typedef struct {
    int order_id;
} Order;

static Order queue[QUEUE_CAPACITY];
static int queue_size = 0;
static int queue_front = 0;
static int queue_rear = 0;
static int orders_prepared = 0;
static int orders_delivered = 0;
static int next_order_id = 1;
static int production_done = 0;

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t not_full = PTHREAD_COND_INITIALIZER;
static pthread_cond_t not_empty = PTHREAD_COND_INITIALIZER;

static void enqueue(Order order)
{
    queue[queue_rear] = order;
    queue_rear = (queue_rear + 1) % QUEUE_CAPACITY;
    queue_size++;
}

static Order dequeue(void)
{
    Order order = queue[queue_front];
    queue_front = (queue_front + 1) % QUEUE_CAPACITY;
    queue_size--;
    return order;
}

static void *kitchen_thread(void *arg)
{
    int i;
    (void)arg;

    for (i = 0; i < TOTAL_ORDERS; i++) {
        sleep(2);

        pthread_mutex_lock(&lock);
        while (queue_size == QUEUE_CAPACITY) {
            printf("[Kitchen] Queue full. Waiting...\n");
            fflush(stdout);
            pthread_cond_wait(&not_full, &lock);
        }

        Order order;
        order.order_id = next_order_id++;
        enqueue(order);
        orders_prepared++;
        printf("[Kitchen] Prepared order %d | Queue size: %d\n", order.order_id, queue_size);
        fflush(stdout);

        pthread_cond_signal(&not_empty);
        pthread_mutex_unlock(&lock);
    }

    pthread_mutex_lock(&lock);
    production_done = 1;
    pthread_cond_broadcast(&not_empty);
    pthread_mutex_unlock(&lock);
    return NULL;
}

static void *delivery_thread(void *arg)
{
    (void)arg;

    while (1) {
        pthread_mutex_lock(&lock);
        while (queue_size == 0 && !production_done) {
            printf("[Delivery] Queue empty. Waiting...\n");
            fflush(stdout);
            pthread_cond_wait(&not_empty, &lock);
        }

        if (queue_size == 0 && production_done) {
            pthread_mutex_unlock(&lock);
            break;
        }

        Order order = dequeue();
        printf("[Delivery] Starting delivery for order %d | Queue size: %d\n", order.order_id, queue_size);
        fflush(stdout);
        pthread_cond_signal(&not_full);
        pthread_mutex_unlock(&lock);

        sleep(4);

        pthread_mutex_lock(&lock);
        orders_delivered++;
        printf("[Delivery] Completed delivery for order %d\n", order.order_id);
        fflush(stdout);
        pthread_mutex_unlock(&lock);
    }

    return NULL;
}

static void *monitor_thread(void *arg)
{
    (void)arg;

    while (1) {
        sleep(5);

        pthread_mutex_lock(&lock);
        printf("[Monitor] Orders prepared: %d | Orders delivered: %d | Current Queue size: %d\n",
               orders_prepared, orders_delivered, queue_size);
        fflush(stdout);

        if (production_done && orders_delivered >= TOTAL_ORDERS) {
            pthread_mutex_unlock(&lock);
            break;
        }
        pthread_mutex_unlock(&lock);
    }

    return NULL;
}

int main(void)
{
    pthread_t kitchen;
    pthread_t delivery;
    pthread_t monitor;

    printf("Order processing system started (queue capacity = %d, total orders = %d)\n",
           QUEUE_CAPACITY, TOTAL_ORDERS);
    fflush(stdout);

    pthread_create(&kitchen, NULL, kitchen_thread, NULL);
    pthread_create(&delivery, NULL, delivery_thread, NULL);
    pthread_create(&monitor, NULL, monitor_thread, NULL);

    pthread_join(kitchen, NULL);
    pthread_join(delivery, NULL);
    pthread_join(monitor, NULL);

    printf("All orders processed. System shutting down.\n");
    return 0;
}
