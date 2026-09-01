#include <stdio.h>
#include <pthread.h>
#include <sys/types.h>
#include <unistd.h>

#include <sys/syscall.h>  // 包含 syscall 的定义

// 定义 gettid() 的封装函数
pid_t gettid() {
    return syscall(SYS_gettid);
}

void* thread_function(void* arg) {
    pid_t tid = gettid();

    printf("This is the thread,tid = %d, TID: %ld\n",tid, (long)pthread_self());
    sleep(1);
    return NULL;
}

int main() {
    pthread_t tid;
    pthread_t tid2;
    int i;
    int ret;

    for(i=0;i<20;i++)
    {
        ret = pthread_create(&tid, NULL, thread_function, NULL);
        ret = pthread_create(&tid2, NULL, thread_function, NULL);

        if (ret != 0) {
            perror("pthread_create failed");
            return 1;
        }
    
        printf("Main thread, TID: %ld, Created thread TID: %ld\n", (long)pthread_self(), tid);
        pthread_join(tid, NULL);  // 等待线程结束
        pthread_join(tid2, NULL);  // 等待线程结束
    }

    return 0;
}