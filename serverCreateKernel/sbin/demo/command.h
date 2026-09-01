#ifndef __COMMAND_H__
#define __COMMAND_H__

/*
#ifdef _WIN32
    #define KS_WIN
#endif
*/

#ifdef KS_WIN
    #include<winsock.h>
    #include<windows.h>
    #include<stdlib.h>
    #include<string.h>
    #include<iostream>
    #include<stdio.h>
    #define KS_WIN

    #pragma comment( lib, "ws2_32.lib" )
#else
    #ifdef KS_KERNEL 
        #include <linux/kernel.h>
        #include <linux/module.h>
        #include <linux/eventpoll.h>
    #else
        #include <sys/socket.h>
        #include <netinet/in.h>
        #include <netinet/ip.h>
        #include <sys/types.h>
        #include <arpa/inet.h>
        #include <unistd.h>
        #include <mqueue.h>
        #include <sys/wait.h>
        #include <fcntl.h>
        #include <sys/epoll.h>
        #include <sys/time.h>
        #include <sys/resource.h>
        #include <string.h>
        #include <stdio.h>
    #endif
#endif

#define INT int
#define VOID void
#define UINT unsigned int 
#define UCHAR unsigned char
#define UINT64 unsigned int64
#define ULONG unsigned long
#define UINT32 uint32_t
#define CHAR char
#define STATIC static

#define ERROR_SUCCESS (ULONG)(0)
#define ERROR_FAIL (ULONG)(-1)

#define RETURN_FAIL (-1)

#define IN 
#define OUT 

#ifdef KS_KERNEL
    #define PrintLog(logLevel, fmt, ...) printk("%s" "[KS] " fmt, (logLevel) ? logLevel : KERN_INFO, ##__VA_ARGS__)
    #define PrintLogError(fmt, ...) PrintLog(KERN_ERR,fmt, ##__VA_ARGS__)
    #define PrintLogInfo(fmt, ...) PrintLog(KERN_INFO,fmt, ##__VA_ARGS__)
    #define PrintLogComman(strInfo, ...) PrintLogError(strInfo, ##__VA_ARGS__)
#else
    #include <pthread.h>
    static pthread_mutex_t printf_mutex = PTHREAD_MUTEX_INITIALIZER;
    #define PrintLog(fmt, ...) do { \
        pthread_mutex_lock(&printf_mutex); \
        printf("[KS] " fmt "\n", ##__VA_ARGS__); \
        pthread_mutex_unlock(&printf_mutex); \
    } while (0)

    #define PrintLogComman(strInfo, ...) PrintLog(strInfo, ##__VA_ARGS__)
#endif


/* 判断有效性，-1则打印并返回-1*/
#define ERROR_JUDGE_INVALID_NUM(inputValue, strParam) \
    do { \
        if ((inputValue) < 0) { \
            PrintLogComman("%s value is %d\n", (strParam), (inputValue)); \
            return RETURN_FAIL; \
        } \
    } while(0)

/* 判断有效性，-1则打印并返回NULL*/
#define ERROR_JUDGE_INVALID_NULL(inputValue, strParam) \
    do { \
        if ((inputValue) < 0) { \
            PrintLogComman("%s value is %d\n", (strParam), (inputValue)); \
            return NULL; \
        } \
    } while(0)

/* 判断有效性，是否失败*/
#define ERROR_JUDGE_INVALID_RETURN_NUM(inputValue, strParam) \
    do { \
        if (ERROR_FAIL == inputValue) { \
            PrintLogComman("%s value is %d\n", (strParam), (inputValue)); \
            return RETURN_FAIL; \
        } \
    } while(0)

#endif


