#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/net.h>
#include <linux/in.h>
#include <linux/socket.h>
#include <net/sock.h>
#include <linux/eventpoll.h>
#include <linux/kthread.h>
#include <linux/delay.h>
#include <linux/kallsyms.h>

#include "command.h"

/*
    服务器端的配置，加载到内核态
*/

/* 定义函数指针类型 */
typedef int (*ep_poll_t)(struct eventpoll *ep, 
                        struct epoll_event __user *events,
                        int maxevents, long timeout);

/* epoll wait的函数指针 */
static ep_poll_t g_epEpollFunc = NULL;

/* 服务器端socket数据 */
static struct socket* g_pstSocKetServer;

/* 全局变量,用于存储内核线程 */
static struct task_struct *g_pstSerRunProcThread;

/* epoll事件配置 */
static struct eventpoll *g_pstSerEventEpoll;

static int g_iSocKetServer;

/* 
    Name:   kel_ser_PthreadFun
    描述:   服务器线程处理
    IN:     None
    OUT:    None
    Return  ERROR_SUCCESS  成功
            ERROR_FAIL     失败

static void *kel_ser_PthreadFun(void *arg)
{
    UINT uiReadNum;
    UINT uiWriteNum;
    struct sockaddr_in cliAddr;
    socklen_t cliLen;
    UCHAR aucBuf[SEND_RECV_BUF_SIZE] = {0};
    CHAR acIpStr[16];
    

    PrintLog("this recvfrom start");

    cliLen = sizeof(cliAddr);;
    uiReadNum = recvfrom(g_pstSocKetServer, aucBuf, SEND_RECV_BUF_SIZE, 0,
                         (struct sockaddr *)&cliAddr, &cliLen);
    ERROR_JUDGE_INVALID_NULL(uiReadNum, "read result");
    
    inet_ntop(AF_INET, &cliAddr.sin_addr, acIpStr, sizeof(acIpStr));
    PrintLog("this recvfrom end,%s , %d",acIpStr,ntohs(cliAddr.sin_port));

    sleep(5);
    
    PrintLog("this send start");

    uiWriteNum = sendto(g_pstSocKetServer, aucBuf, SEND_RECV_BUF_SIZE, 0,
                        (struct sockaddr *)&cliAddr, sizeof(cliAddr));
    ERROR_JUDGE_INVALID_NULL(uiReadNum, "send result");

    PrintLog("this send end");
    pthread_exit(NULL);

    return NULL;
}
*/

// // 初始化 - 查找符号
// static int kel_ser_InitEpollSymbol(void)
// {
//     /* 查找 ep_poll 函数地址 */
//     g_epEpollFunc = (ep_poll_t)kallsyms_lookup_name("ep_poll");
//     if (!g_epEpollFunc)
//     {
//         PrintLogComman("Failed to find ep_poll symbol\n");
//         return -ENOENT;
//     }

//     return 0;
// }

// /* 使用 ep_poll */
// int kel_ser_EpollWait(struct eventpoll *ep,
//                       struct epoll_event *events,
//                       int maxevents, int timeout_ms)
// {
//     if (!g_epEpollFunc)
//     {
//         PrintLogComman("ep_poll not initialized\n");
//         return -EINVAL;
//     }

//     // 直接调用内核的 ep_poll 函数
//     return g_epEpollFunc(ep, events, maxevents,
//                         timeout_ms < 0 ? timeout_ms : msecs_to_jiffies(timeout_ms));
// }

// /* 
//     Name:   kel_ser_RunProc
//     描述:   主执行，创建epon并监听
//     IN:     None
//     OUT:    None
//     Return  ERROR_SUCCESS  成功
//             ERROR_FAIL     失败
// */
// static int kel_ser_RunProc(void *pVoid)
// {
//     int iRet;
//     int iNfds;
//     UINT uiIndex;
//     struct epoll_event eventsList[MAX_EPOLL_SIZE];
//     struct socket *pstTempSock = NULL; 

//     struct msghdr kstMsghdr = {0};
//     struct kvec kstVecInfo;
//     struct sockaddr_storage kstSockAddressStorage;
//     struct sockaddr_in *pstSocketAddrIn = NULL;

//     size_t siLen;
//     UCHAR aucBuf[SEND_RECV_BUF_SIZE] = {0};
//     CHAR acIpStr[16];

//     /* 绑定接收数据 */
//     kstMsghdr.msg_name = &kstSockAddressStorage;
//     kstMsghdr.msg_namelen = sizeof(kstSockAddressStorage);

//     while (!kthread_should_stop())
//     {
//         /* 等待事件 */
//         iNfds = kel_ser_EpollWait(g_pstSerEventEpoll, eventsList, MAX_EPOLL_SIZE, 1000);
//         if (iNfds <= 0)
//         {
//             continue;
//         }

//         /* 处理所有事件 */
//         for (uiIndex = 0; uiIndex < iNfds; ++uiIndex)
//         {
//             pstTempSock = eventsList[uiIndex].data.ptr;
//             if(g_pstSocKetServer == pstTempSock)
//             {
//                 PrintLogComman("[g_pstSocKetServer == pstTempSock]");
//             }

//             // 接收数据
//             kstVecInfo.iov_base = aucBuf;
//             kstVecInfo.iov_len = sizeof(aucBuf);
//             siLen = kernel_recvmsg(g_pstSocKetServer, &kstMsghdr, &kstVecInfo, 1, kstVecInfo.iov_len, MSG_DONTWAIT);
//             if (siLen <= 0) {
//                 continue;
//             }

//             if (kstSockAddressStorage.ss_family == AF_INET) {
//                 pstSocketAddrIn = (struct sockaddr_in *)&kstSockAddressStorage;
//                 PrintLogComman("Received %d bytes from %pI4:%d\n",
//                                siLen, &(pstSocketAddrIn->sin_addr), ntohs(pstSocketAddrIn->sin_port));
//             }

//             // 回显数据（可选）
//             kernel_sendmsg(g_pstSocKetServer, &kstMsghdr, &kstVecInfo, 1, siLen);
//         }
//     }

//     return ERROR_SUCCESS;
// }


/* 
    Name:   kel_ser_PthreadFun
    描述:   服务器相关配置初始化
    IN:     None
    OUT:    None
    Return  ERROR_SUCCESS  成功
            ERROR_FAIL     失败
*/
// 模块初始化函数
static int __init kel_ser_IninServer(void)
{
    struct sockaddr_in stSerAddr;
    int iRet;
    int iSerSocket;

    int iKdpfd;
    int iNfds;
    int iRet;
    UINT uiIndex;
    struct epoll_event ev;
    struct epoll_event eventsList[MAX_EPOLL_SIZE];

    g_iSocKetServer = socket(AF_INET, SOCK_DGRAM, 0);
    PrintLogComman("socket create sock = %d",g_iSocKetServer);

    stSerAddr.sin_family = AF_INET;
    stSerAddr.sin_port = htons(SERVER_PORT);
    stSerAddr.sin_addr.s_addr = htons(INADDR_ANY);
    // inet_pton(AF_INET,"192.168.47.132",&(stSerAddr.sin_addr));

    iRet = bind(g_iSocKetServer, (struct sockaddr *)&stSerAddr, sizeof(stSerAddr));
    PrintLogComman("bind result=%d",iRet);


    
    /* 创建 epoll 句柄，把监听 socket 加入到 epoll 集合里 */
    iKdpfd = epoll_create(MAX_EPOLL_SIZE);

    ev.events = EPOLLIN | EPOLLET; // 加入连接时提醒
    ev.data.fd = g_iSocKetServer;
    iRet = epoll_ctl(iKdpfd, EPOLL_CTL_ADD, g_iSocKetServer, &ev);
    PrintLogComman("epoll_ctl result iRet=%d",iRet);

    // g_pstSerRunProcThread = kthread_run(kel_ser_RunProc, NULL, "serQQ");
    // if (IS_ERR(g_pstSerRunProcThread)) {
    //     iRet = PTR_ERR(g_pstSerRunProcThread);
    //     PrintLogComman("Thread creation failed: %d\n", iRet);
    //     return ERROR_FAIL;
    // }

    return ERROR_SUCCESS;

}

// 模块退出函数
static void __exit kel_ser_ExitServer(void)
{
    int iRet;

    /* 释放申请的数据 */
    if (g_pstSerRunProcThread && !IS_ERR(g_pstSerRunProcThread)) {
        iRet = kthread_stop(g_pstSerRunProcThread);
        if (iRet) {
            printk(KERN_ERR "Thread stop failed: %d\n", iRet);
        }
        if (g_pstSocKetServer) sock_release(g_pstSocKetServer);
        if (g_pstSerEventEpoll) ep_free(g_pstSerEventEpoll);
    }

    printk(KERN_ERR "Add task module unloaded\n");
}


module_init(kel_ser_IninServer);
module_exit(kel_ser_ExitServer);

MODULE_LICENSE("SER");
MODULE_AUTHOR("kys47478");
MODULE_DESCRIPTION("Simple Add Task in Kernel");

// 导出给用户空间的函数
// EXPORT_SYMBOL(kernel_add);
