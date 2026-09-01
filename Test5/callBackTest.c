#include <stdio.h>

// typedef void (*TaskCallback)(int);


// void myTaskCallback(int status) {
//     if (status == 0) {
//         printf("Task completed successfully.\n");
//     } else {
//         printf("Task failed with status: %d\n", status);
//     }
// }


// 定义回调函数类型
typedef void (*TaskCallback)(int);

// 定义任务结构
typedef struct {
    TaskCallback callback;  // 回调函数指针
} Task;

// 模拟一个异步任务
void performTask(Task* task, int taskResult) {
    // 执行任务...
    printf("Performing task...\n");
    
    // 模拟任务结束
    printf("Task finished.\n");
    
    // 调用回调函数
    if (task->callback) {
        task->callback(taskResult);
    }
}

// 注册回调函数
void registerTaskCallback(Task* task, TaskCallback callback) {
    task->callback = callback;
}

int main() {
    // 创建任务
    Task myTask;
    
    // 注册回调函数
    registerTaskCallback(&myTask, myTaskCallback);
    
    // 执行任务，并传递任务结果
    performTask(&myTask, 0); // 0 表示任务成功完成
    performTask(&myTask, -1); // -1 表示任务失败

    return 0;
}
