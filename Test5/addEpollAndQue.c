#include <sys/epoll.h>
#include <sys/eventfd.h>
#include <unistd.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#define MAX_EVENTS 10

int efd=0;

typedef struct {
    int data[100];
    int front;
    int rear;
} Queue;

void initQueue(Queue *q) {
    q->front = 0;
    q->rear = 0;
}

int isQueueEmpty(Queue *q) {
    return q->front == q->rear;
}

void enqueue(Queue *q, int item) {
    q->data[q->rear++] = item;
}

int dequeue(Queue *q) {
    return q->data[q->front++];
}

void* producer(void* arg) {
    Queue* queue = (Queue*)arg;
    // efd = eventfd(0, 0);
    printf("producer efd = %d,\r\n",efd);
    if (efd == -1) {
        perror("eventfd");
        return NULL;
    }

    for (int i = 0; i < 10; ++i) {
        enqueue(queue, i);

        write(1,"this is producer\r\n",sizeof("this is producer\r\n"));
        sleep(1);
    }

    uint64_t u = 0;
    if (write(efd, &u, sizeof(uint64_t)) != sizeof(uint64_t)) {
        perror("write");
    }

    // close(efd);
    return NULL;
}

void* consumer(void* arg) {
    Queue* queue = (Queue*)arg;
    char buf[128];
    memset(buf,0,128);

    int epfd = epoll_create1(0);
    if (epfd == -1) {
        perror("epoll_create1");
        return NULL;
    }

    efd = eventfd(0, 0);
    printf("efd = %d,\r\n",efd);
    if (efd == -1) {
        perror("eventfd");
        return NULL;
    }

    struct epoll_event ev, events[MAX_EVENTS];
    ev.events = EPOLLIN;
    ev.data.fd = efd;

    if (epoll_ctl(epfd, EPOLL_CTL_ADD, efd, &ev) == -1) {
        perror("epoll_ctl");
        close(epfd);
        return NULL;
    }
    while (1) {
        int nfds = epoll_wait(epfd, events, MAX_EVENTS, -1);
        if (nfds == -1) {
            perror("epoll_wait");
            break;
        }
        write(1,"get event\r\n",sizeof("get event\r\n"));
        for (int i = 0; i < nfds; ++i) {
            if (events[i].data.fd == efd) {
                uint64_t u;
                if (read(efd, &u, sizeof(uint64_t)) != sizeof(uint64_t)) {
                    perror("read");
                }
                while (!isQueueEmpty(queue)) {
                    int item = dequeue(queue);
                    snprintf(buf, 128, "Consumed: %d\r\n", item);
                    write(1,buf,128);
                    memset(buf,0,128);
                }
            }
        }
    }

    close(epfd);
    close(efd);
    return NULL;
}



int main() {
    Queue queue;
    initQueue(&queue);

    pthread_t producer_thread, consumer_thread;

    if (pthread_create(&consumer_thread, NULL, consumer, &queue) != 0) {
        perror("pthread_create consumer");
        return EXIT_FAILURE;
    }
    sleep(1);
    if (pthread_create(&producer_thread, NULL, producer, &queue) != 0) {
        perror("pthread_create producer");
        return EXIT_FAILURE;
    }

    
    pthread_join(producer_thread, NULL);
    pthread_join(consumer_thread, NULL);

    return 0;
}

