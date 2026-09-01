#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <sys/types.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <string.h>

/* 临时写*/
#include "../include/command.h"

static int g_iSocKetClient;

int main()
{
    struct sockaddr_in cliAddr,serAddr,serAddrLis;
    socklen_t serLen;
    UINT uiReadNum;
    UINT uiWriteNum;
    char aucBuf[SEND_RECV_BUF_SIZE];
    UINT uiIndex;

    g_iSocKetClient = socket(AF_INET, SOCK_DGRAM, 0);
    ERROR_JUDGE_INVALID_NUM(g_iSocKetClient, "socket result");

    serAddr.sin_family = AF_INET;
    serAddr.sin_port = htons(SERVER_PORT);
    inet_pton(AF_INET, "114.55.229.106", &(serAddr.sin_addr));
    serLen = sizeof(serAddr);

    strcpy(aucBuf, "hello this is client\n");
    uiWriteNum = sendto(g_iSocKetClient, aucBuf, SEND_RECV_BUF_SIZE, 0,
                        (struct sockaddr *)&serAddr, serLen);
    ERROR_JUDGE_INVALID_NUM(uiWriteNum, "sendto result");

    memset(aucBuf, 0, SEND_RECV_BUF_SIZE);

    PrintLog("this recv start");

    uiReadNum = recvfrom(g_iSocKetClient, aucBuf, SEND_RECV_BUF_SIZE, 0,
                         (struct sockaddr *)&serAddr, &serLen);
    ERROR_JUDGE_INVALID_NUM(uiWriteNum, "recvfrom result");

    PrintLog("this recv end");

    printf("%s", aucBuf);
}