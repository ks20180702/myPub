/* kernel_user_recv.cpp - 用户态接收内核 netlink 消息
 *
 * 创建 netlink socket，加入 group 1，循环接收内核广播
 *
 * 编译：g++ -std=c++11 -Wall kernel_user_recv.cpp -o kernel_recv
 */
#include <iostream>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <sys/socket.h>
#include <linux/netlink.h>
#include <unistd.h>
#include "common.h"

#define NETLINK_USER       31      /* 与 kernel_msg.c 保持一致 */
#define BROADCAST_GROUP    1       /* 与 kernel_msg.c 保持一致 */
#define MAX_PAYLOAD        256

static int g_iSockFd = -1;

int main()
{
    /* 1. 创建 netlink socket */
    g_iSockFd = socket(PF_NETLINK, SOCK_RAW, NETLINK_USER);
    if (g_iSockFd < 0) {
        perror("socket");
        return 1;
    }

    /* 2. bind 到自己的 PID */
    struct sockaddr_nl sa;
    memset(&sa, 0, sizeof(sa));
    sa.nl_family = AF_NETLINK;
    sa.nl_pid    = getpid();      /* 用 PID 防止和其他进程冲突 */
    sa.nl_groups = 0;

    if (bind(g_iSockFd, (struct sockaddr *)&sa, sizeof(sa)) < 0) {
        perror("bind");
        close(g_iSockFd);
        return 1;
    }

    /* 3. 加入广播组 group 1 */
    unsigned int group = BROADCAST_GROUP;
    if (setsockopt(g_iSockFd, SOL_NETLINK, NETLINK_ADD_MEMBERSHIP,
                   &group, sizeof(group)) < 0) {
        perror("setsockopt NETLINK_ADD_MEMBERSHIP");
        close(g_iSockFd);
        return 1;
    }

    std::cout << "[kernel_recv] listening on netlink="
              << NETLINK_USER << " group=" << BROADCAST_GROUP
              << " pid=" << getpid() << std::endl;

    /* 4. 循环接收 */
    char buf[MAX_PAYLOAD];
    while (true) {
        struct sockaddr_nl src_sa;
        socklen_t src_len = sizeof(src_sa);

        ssize_t n = recvfrom(g_iSockFd, buf, sizeof(buf), 0,
                             (struct sockaddr *)&src_sa, &src_len);
        if (n < 0) {
            perror("recvfrom");
            break;
        }

        /* 解析 nlmsghdr */
        struct nlmsghdr *nlh = (struct nlmsghdr *)buf;
        if (!NLMSG_OK(nlh, (unsigned)n)) {
            std::cerr << "[kernel_recv] bad NLMSG, len=" << n << std::endl;
            continue;
        }

        if (nlh->nlmsg_type != NLMSG_DONE) {
            std::cerr << "[kernel_recv] skip type=" << nlh->nlmsg_type
                      << std::endl;
            continue;
        }

        struct kernel_msg *msg = (struct kernel_msg *)NLMSG_DATA(nlh);
        std::cout << "[kernel_recv] seq=" << msg->seq
                  << " val=" << msg->kernel_val
                  << " data=" << msg->data
                  << " (from kernel pid=" << src_sa.nl_pid << ")"
                  << std::endl;
    }

    close(g_iSockFd);
    return 0;
}
