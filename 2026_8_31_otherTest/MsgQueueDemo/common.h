/* common.h - 用户态/内核态共享的消息结构
 *
 * 用 #ifdef __KERNEL__ 切换头文件：
 *   - 内核态：linux/types.h
 *   - 用户态：cstdint（C++）
 */
#ifndef COMMON_H
#define COMMON_H

#ifdef __KERNEL__
#include <linux/types.h>
#else
#include <cstdint>
#include <cstring>
#endif

/* 用户态消息队列用的消息格式（POSIX mq 负载） */
struct user_msg {
    long mtype;        /* 消息类型 */
    int  seq;          /* 序号 */
    char data[64];     /* 数据 */
};

/* 内核→用户态消息格式（netlink 负载） */
struct kernel_msg {
    int  seq;          /* 序号 */
    int  kernel_val;   /* 内核侧产生的值 */
    char data[64];     /* 文本数据 */
};

#endif /* COMMON_H */
