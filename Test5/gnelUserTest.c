#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netlink/netlink.h>
#include <netlink/msg.h>
#include <netlink/genl/genl.h>
#include <netlink/genl/ctrl.h>

#define MY_GENL_FAMILY_NAME "MY_GENL_FAMILY"
#define MY_CMD_ECHO 0

static int family_id;

static int send_msg_to_kernel(struct nl_sock *sock, const char *msg) {
    struct nl_msg *nlmsg;
    int err;

    // 分配netlink消息
    nlmsg = nlmsg_alloc();
    if (!nlmsg) {
        printf("Failed to allocate netlink message.\n");
        return -1;
    }

    // 构造Generic Netlink消息头
    genlmsg_put(nlmsg, NL_AUTO_PORT, NL_AUTO_SEQ, family_id, 0, 0, MY_CMD_ECHO, 1);

    // 添加字符串作为属性
    nla_put_string(nlmsg, 1, msg);

    // 发送消息
    err = nl_send_auto(sock, nlmsg);
    nlmsg_free(nlmsg);
    if (err < 0) {
        printf("Failed to send message to kernel.\n");
        return err;
    }

    return 0;
}

int main(int argc, char **argv) {
    struct nl_sock *sock;
    int err;

    // 创建netlink套接字
    sock = nl_socket_alloc();
    if (!sock) {
        printf("Failed to allocate netlink socket.\n");
        return -1;
    }

    // 连接到Generic Netlink系统
    if (genl_connect(sock)) {
        printf("Failed to connect to Generic Netlink.\n");
        return -1;
    }

    // 查找Generic Netlink家族ID
    family_id = genl_ctrl_resolve(sock, MY_GENL_FAMILY_NAME);
    if (family_id < 0) {
        printf("Failed to resolve family name.\n");
        return -1;
    }

    // 发送消息到内核
    if (argc > 1) {
        send_msg_to_kernel(sock, argv[1]);
    } else {
        printf("Usage: %s <message>\n", argv[0]);
    }

    // 释放netlink套接字
    nl_socket_free(sock);

    return 0;
}