#ifndef __COMMAND_H__
#define __COMMAND_H__

#define UINT unsigned int 
#define UCHAR unsigned char
#define UINT64 unsigned int64
#define CHAR char

#ifdef _WIN32
//    #define WIN32_LEAN_AND_MEAN
    #include<winsock.h>
    #include<windows.h>
    #include<stdlib.h>
    #include<string.h>
    #include<iostream>
    #include<stdio.h>
    //#include<WinSock2.h>
//    #include<ws2tcpip.h>
    #pragma comment( lib, "ws2_32.lib" )
#else
    #include <linux/kernel.h>
    #include <linux/module.h>
    #include <linux/eventpoll.h>
    #define KS_KERNEL
#endif



#define SERVER_PROGRAM

#define SERVER_PORT 7070
#define CLIEND_PORT 7071
#define SEND_RECV_BUF_SIZE 1024

#define MAX_EPOLL_SIZE 100

#define ERROR_SUCCESS (0)
#define ERROR_FAIL (-1)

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
            return ERROR_FAIL; \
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
#endif


