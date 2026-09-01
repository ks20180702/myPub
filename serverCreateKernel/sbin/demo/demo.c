
#include "command.h"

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

int main()
{    
    INT iRet;
    mqd_t mqNum;
    SBIN_SERVER_MESSAGE_S stTempInfo;
    SBIN_SERVER_MESSAGE_TEMP_S stData;

    stData.uiNum = 10;
    snprintf(stData.aucUserName, 10, "ks_test");


    stTempInfo.uiEvents = 0;
    stTempInfo.uiSubEvents = 0xff;
    stTempInfo.pUserData = (VOID *)&stData;

    mqNum = mq_open("/COMM", O_CREAT | O_RDWR, 0644, NULL);
    iRet = mq_send(mqNum, (CHAR *)&stTempInfo, sizeof(stTempInfo), 1);
    printf("sq_send err = %d\n",iRet);

    return 0;
}