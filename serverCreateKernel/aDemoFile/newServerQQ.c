#include <sys/wait.h>
#include <fcntl.h>
#include <sys/epoll.h>
#include <sys/time.h>
#include <sys/resource.h>


#include "command.h"
/*
    服务器端的配置，加载到内核态
*/


static int g_iSocKetServer;

/* 
    Name:   kel_ser_PthreadFun
    描述:   服务器线程处理
    IN:     None
    OUT:    None
    Return  ERROR_SUCCESS  成功
            ERROR_FAIL     失败
*/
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
    uiReadNum = recvfrom(g_iSocKetServer, aucBuf, SEND_RECV_BUF_SIZE, 0,
                         (struct sockaddr *)&cliAddr, &cliLen);
    ERROR_JUDGE_INVALID_NULL(uiReadNum, "read result");
    
    inet_ntop(AF_INET, &cliAddr.sin_addr, acIpStr, sizeof(acIpStr));
    PrintLog("this recvfrom end,%s , %d",acIpStr,ntohs(cliAddr.sin_port));

    sleep(5);
    
    PrintLog("this send start");

    uiWriteNum = sendto(g_iSocKetServer, aucBuf, SEND_RECV_BUF_SIZE, 0,
                        (struct sockaddr *)&cliAddr, sizeof(cliAddr));
    ERROR_JUDGE_INVALID_NULL(uiReadNum, "send result");

    PrintLog("this send end");
    pthread_exit(NULL);

    return NULL;
}

/* 
    Name:   kel_ser_CreateSerDeal
    描述:   创建处理线程
    IN:     iFdValue fd号
    OUT:    None
    Return  ERROR_SUCCESS  成功
            ERROR_FAIL     失败
*/
static int kel_ser_CreateSerDeal(int iFdValue)
{
    int iRet;
    pthread_attr_t myThreadAttr;
    pthread_t myThread;
    if (iFdValue == g_iSocKetServer)
    {
        /*初始化属性值，均设为默认值*/
        pthread_attr_init(&myThreadAttr);
        pthread_attr_setscope(&myThreadAttr, PTHREAD_SCOPE_SYSTEM);
        /*  设置线程为分离属性*/
        pthread_attr_setdetachstate(&myThreadAttr, PTHREAD_CREATE_DETACHED);

        if (0 != pthread_create(&myThread, &myThreadAttr, kel_ser_PthreadFun,NULL))
        {
            ERROR_JUDGE_INVALID_NUM(ERROR_FAIL, "pthread_creat result");
        }
    }

    return ERROR_SUCCESS;
}


/* 
    Name:   kel_ser_RunProc
    描述:   主执行，创建epon并监听
    IN:     None
    OUT:    None
    Return  ERROR_SUCCESS  成功
            ERROR_FAIL     失败
*/
static int kel_ser_RunProc()
{
    int iKdpfd;
    int iNfds;
    int iRet;
    UINT uiIndex;
    struct epoll_event ev;
    struct epoll_event eventsList[MAX_EPOLL_SIZE];
    
    /* 创建 epoll 句柄，把监听 socket 加入到 epoll 集合里 */
    iKdpfd = epoll_create(MAX_EPOLL_SIZE);

    ev.events = EPOLLIN | EPOLLET; // 加入连接时提醒
    ev.data.fd = g_iSocKetServer;
    iRet = epoll_ctl(iKdpfd, EPOLL_CTL_ADD, g_iSocKetServer, &ev);
    ERROR_JUDGE_INVALID_NUM(iRet, "epoll_ctl result");

    while (1)
    {
        /* 等待有事件发生 */
        iNfds = epoll_wait(iKdpfd, eventsList, MAX_EPOLL_SIZE, -1);
        ERROR_JUDGE_INVALID_NUM(iNfds, "epoll_wait result");

        /* 处理所有事件 */
        for (uiIndex = 0; uiIndex < iNfds; ++uiIndex)
        {
            PrintLog("this eventsList[uiIndex].data.fd = %u",eventsList[uiIndex].data.fd);
            kel_ser_CreateSerDeal(eventsList[uiIndex].data.fd);
        }
    }

    return ERROR_SUCCESS;
}


/* 
    Name:   kel_ser_PthreadFun
    描述:   服务器相关配置初始化
    IN:     None
    OUT:    None
    Return  ERROR_SUCCESS  成功
            ERROR_FAIL     失败
*/
static int kel_ser_IninServer()
{
    struct sockaddr_in stSerAddr;
    int iRet;
    int iSerSocket;

    g_iSocKetServer = socket(AF_INET, SOCK_DGRAM, 0);
    ERROR_JUDGE_INVALID_NUM(g_iSocKetServer, "socket create");

    stSerAddr.sin_family = AF_INET;
    stSerAddr.sin_port = htons(SERVER_PORT);
    stSerAddr.sin_addr.s_addr = htons(INADDR_ANY);
    // inet_pton(AF_INET,"192.168.47.132",&(stSerAddr.sin_addr));

    iRet = bind(g_iSocKetServer, (struct sockaddr *)&stSerAddr, sizeof(stSerAddr));
    ERROR_JUDGE_INVALID_NUM(iRet, "bind result");

    PrintLog("this g_iSocKetServer = %u",g_iSocKetServer);

    iRet = kel_ser_RunProc();
    ERROR_JUDGE_INVALID_NUM(iRet, "RunProc result");

    return ERROR_SUCCESS;
}

int main()
{
    int iRet;

    printf("[main] start \n");

    iRet = kel_ser_IninServer();

    printf("[info] iRet=%d", iRet);
    return 0;
}