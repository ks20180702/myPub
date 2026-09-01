/* user_mq_sender.cpp - 用户态消息队列发送端
 *
 * 用 POSIX 消息队列（mqueue）实现 用户↔用户 通信
 * 编译：g++ -std=c++11 -Wall user_mq_sender.cpp -lrt -o user_sender
 */
#include <iostream>
#include <cstring>
#include <cstdio>
#include <fcntl.h>
#include <sys/stat.h>
#include <mqueue.h>
#include <unistd.h>
#include "common.h"

#define MQ_NAME "/test_mq_demo"

int main()
{
    struct mq_attr attr;
    attr.mq_flags   = 0;
    attr.mq_maxmsg  = 10;
    attr.mq_msgsize = sizeof(struct user_msg);
    attr.mq_curmsgs = 0;

    mqd_t mqd = mq_open(MQ_NAME, O_CREAT | O_WRONLY, 0644, &attr);
    if (mqd == (mqd_t)-1) {
        perror("mq_open");
        return 1;
    }

    std::cout << "[user_sender] MQ opened: " << MQ_NAME
              << ", sending 5 messages..." << std::endl;

    for (int i = 0; i < 5; i++) {
        struct user_msg msg;
        memset(&msg, 0, sizeof(msg));
        msg.mtype = 1;
        msg.seq   = i;
        snprintf(msg.data, sizeof(msg.data), "hello_from_user_%d", i);

        if (mq_send(mqd, reinterpret_cast<const char *>(&msg),
                    sizeof(msg), /*prio=*/1) < 0) {
            perror("mq_send");
            break;
        }
        std::cout << "[user_sender] sent seq=" << i
                  << " data=" << msg.data << std::endl;
        usleep(200000);
    }

    mq_close(mqd);
    std::cout << "[user_sender] done" << std::endl;
    return 0;
}
