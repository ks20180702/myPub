#ifdef __cplusplus
extern "C" {
#endif

/*
    服务器端的配置，加载到内核态
*/

#include "command.h"



#define SERVER_PROGRAM
#define SERVER_PORT 7070
#define CLIEND_PORT 7071
#define SEND_RECV_BUF_SIZE 1024

#define MAX_EPOLL_SIZE 100

#define COMM_QUE_NAME_LEN (15) /* 通用队列命名长度 */
#define COMM_QUE_LEN (100) /* 通用队列长度 */
#define COMM_QUE_FILE_PATH_LEN (30) /* 通用队列文件路径长度 */


typedef ULONG (*epoll_callback_t)(UINT uiEvent, VOID *pHandle);

/* 定义消息结构 */
typedef struct tagSBIN_SERVER_MESSAGE{
    UINT32 uiEvents;    /* 主类型 */
    UINT32 uiSubEvents; /* 子类型 */
    VOID *pUserData;
}SBIN_SERVER_MESSAGE_S;

/* 定义临时消息结构 */
typedef struct tagSBIN_SERVER_MESSAGE_TEMP{
    UINT32 uiNum;  
    UCHAR aucUserName[10];
}SBIN_SERVER_MESSAGE_TEMP_S;

STATIC INT g_iSocKetServer; /* 服务器地址socket */
STATIC INT g_iEpollServer; /* epoll号*/
STATIC INT g_iQueueServer; /* 队列号*/

STATIC mqd_t g_queMsgCommand; /* 全局通用消息队列 */
STATIC INT g_iQueMsgFd;       /* 全局通用消息队列的fd */

INT ks_comm_CreateServerInfo()
{
    struct sockaddr_in stSerAddr;
    INT iRet;
    INT iSerSocket;

    g_iSocKetServer = socket(AF_INET, SOCK_DGRAM, 0);
    ERROR_JUDGE_INVALID_NUM(g_iSocKetServer, "socket create");

    /* 初始化服务器地址*/
    stSerAddr.sin_family = AF_INET;
    stSerAddr.sin_port = htons(SERVER_PORT);
    stSerAddr.sin_addr.s_addr = htons(INADDR_ANY);
    // inet_pton(AF_INET,"192.168.47.132",&(stSerAddr.sin_addr));

    /* 绑定socket和服务器地址 */
    iRet = bind(g_iSocKetServer, (struct sockaddr *)&stSerAddr, sizeof(stSerAddr));
    ERROR_JUDGE_INVALID_NUM(iRet, "bind result");

    return ERROR_SUCCESS;
}

mqd_t ks_comm_CreateQue(UCHAR *pQueName,UINT uiLen, UINT uiSize)
{
    UCHAR aucQueMame[COMM_QUE_NAME_LEN + 1];
    struct mq_attr stAttrTemp;
    mqd_t mqNum;

    /* 队列存储位置 */
    memset(aucQueMame, 0, COMM_QUE_NAME_LEN+1);
    aucQueMame[0] = '/';
    if(COMM_QUE_NAME_LEN < uiLen)
    {
        uiLen = COMM_QUE_NAME_LEN;
    }
    memcpy(aucQueMame + 1, pQueName, uiLen);
    PrintLogComman("aucQueMame = %s",aucQueMame);

    /* 队列初始属性 */
    stAttrTemp.mq_flags = 0;
    stAttrTemp.mq_maxmsg = uiSize;
    stAttrTemp.mq_msgsize = sizeof(SBIN_SERVER_MESSAGE_S);
    stAttrTemp.mq_curmsgs = 0;

    mqNum= mq_open(aucQueMame, O_CREAT | O_RDWR, 0644, &stAttrTemp);
    if (mqNum == (mqd_t)RETURN_FAIL)
    {
        PrintLogComman("mq_open error");
        return RETURN_FAIL;
    }

    /* need del*/
    PrintLogComman("mqNum =%d", mqNum);

    return mqNum;
}

/* 
    Name:   ks_comm_GetMqFd
    描述:   获取消息队列的fd
            不支持跨平台方案，跨平台需要结合pipe。
    IN:     None
    OUT:    None
    Return  ERROR_SUCCESS  成功
            ERROR_FAIL     失败
*/
UINT ks_comm_GetMqFd(mqd_t mq) {
    INT iMqFd;
    CHAR acFilePath[COMM_QUE_FILE_PATH_LEN];

    /* 通过/proc文件系统获取文件的路径，打开获取fd */
    snprintf(acFilePath, sizeof(acFilePath), "/proc/%d/fd/%d", getpid(), mq);
    iMqFd = open(acFilePath, O_RDONLY | O_NONBLOCK);
    
    return iMqFd;
}


ULONG ks_ser_QueMsgPro(UINT uiEvent, VOID *pHandle)
{
    PrintLogComman("ks_ser_QueMsgPro do ");
    
    sleep(1);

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
STATIC INT ser_InitEpoll()
{
    INT iRet;
    INT iNfds;
    UINT uiIndex;
    struct epoll_event ev;
    struct epoll_event eventsList[MAX_EPOLL_SIZE];
    epoll_callback_t fnCallback; 
    SBIN_SERVER_MESSAGE_S stTempInfo;

    /* 创建 epoll 句柄，把监听 socket 加入到 epoll 集合里 */
    g_iEpollServer = epoll_create(MAX_EPOLL_SIZE);
    ev.events = EPOLLIN | EPOLLET;
    ev.data.ptr = ks_ser_QueMsgPro;
    iRet = epoll_ctl(g_iEpollServer, EPOLL_CTL_ADD, g_iQueMsgFd, &ev);
    ERROR_JUDGE_INVALID_NUM(iRet, "epoll_ctl result");

    while (1)
    {
        /* 等待有事件发生 */
        iNfds = epoll_wait(g_iEpollServer, eventsList, MAX_EPOLL_SIZE, -1);
        ERROR_JUDGE_INVALID_NUM(iNfds, "epoll_wait result");
        
        /* need del */
        PrintLogComman("epoll_wait iNfds = %d\n", iNfds); 

        /* 处理所有事件 */
        for (uiIndex = 0; uiIndex < iNfds; ++uiIndex)
        {
            iRet = mq_receive(g_queMsgCommand, (CHAR *)&stTempInfo, sizeof(SBIN_SERVER_MESSAGE_S), NULL);;
            if(iRet < 0)
            {
                PrintLogComman("mq receive is error %d\n", iRet); 
            }

            fnCallback = (epoll_callback_t)eventsList[uiIndex].data.ptr;
            fnCallback(eventsList[uiIndex].events,(VOID*)&stTempInfo);
        }
    }

    return ERROR_SUCCESS;
}



#if 0
/* 
    Name:   kel_ser_PthreadFun
    描述:   服务器线程处理
    IN:     None
    OUT:    None
    Return  ERROR_SUCCESS  成功
            ERROR_FAIL     失败
*/
STATIC VOID *kel_ser_PthreadFun(VOID *arg)
{
    UINT uiReadNum;
    UINT uiWriteNum;
    struct sockaddr_in cliAddr;
    socklen_t cliLen;
    UCHAR aucBuf[SEND_RECV_BUF_SIZE] = {0};
    CHAR acIpStr[16];
    
    PrintLogComman("this recvfrom start");

    cliLen = sizeof(cliAddr);;
    uiReadNum = recvfrom(g_iSocKetServer, aucBuf, SEND_RECV_BUF_SIZE, 0,
                         (struct sockaddr *)&cliAddr, &cliLen);
    ERROR_JUDGE_INVALID_NULL(uiReadNum, "read result");
    
    inet_ntop(AF_INET, &cliAddr.sin_addr, acIpStr, sizeof(acIpStr));
    PrintLogComman("this recvfrom end,%s , %d",acIpStr,ntohs(cliAddr.sin_port));

    sleep(5);
    
    PrintLogComman("this send start");

    uiWriteNum = sendto(g_iSocKetServer, aucBuf, SEND_RECV_BUF_SIZE, 0,
                        (struct sockaddr *)&cliAddr, sizeof(cliAddr));
    ERROR_JUDGE_INVALID_NULL(uiReadNum, "send result");

    PrintLogComman("this send end");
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
STATIC INT kel_ser_CreateSerDeal(INT iFdValue)
{
    INT iRet;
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


#endif

/* 
    Name:   kel_ser_PthreadFun
    描述:   服务器相关配置初始化
    IN:     None
    OUT:    None
    Return  ERROR_SUCCESS  成功
            ERROR_FAIL     失败
*/
INT sbin_ser_IninServer(VOID)
{
    INT iRet;

    g_queMsgCommand = ks_comm_CreateQue("COMM",sizeof("COMM"),COMM_QUE_LEN);
    ERROR_JUDGE_INVALID_NUM(g_queMsgCommand,"create que");

    g_iQueMsgFd = ks_comm_GetMqFd(g_queMsgCommand);
    ERROR_JUDGE_INVALID_NUM(g_iQueMsgFd,"get fd by que");

    iRet = ks_comm_CreateServerInfo();
    ERROR_JUDGE_INVALID_NUM(iRet,"create server info");

    ser_InitEpoll();

    return ERROR_SUCCESS;
}

#ifdef __cplusplus
}
#endif