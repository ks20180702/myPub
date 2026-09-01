#include <linux/kernel.h>  // 内核头文件，scnprintf 在此定义
#include <stdio.h>
#include <string.h>

void example_scnprintf(void) {
    char buffer[50];
    int written;

    written = scnprintf(buffer, sizeof(buffer), "Hello, %s! Your score is %d.", "world", 42);

    // 打印结果
    pr_info("Formatted String: %s\n", buffer);
    pr_info("Number of characters written (excluding null byte): %d\n", written);
}

int init_module(void) {
    example_scnprintf();
    return 0;
}

void cleanup_module(void) {
    // 模块清理
}

int main()
{
    example_scnprintf();
}