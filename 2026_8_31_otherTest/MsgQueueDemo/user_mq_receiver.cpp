/* user_mq_receiver.cpp - 用户态消息队列接收端
 *
 * 用 POSIX 消息队列实现 用户↔用户 通信
 * 编译：g++ -std=c++11 -Wall user_mq_receiver.cpp -lrt -o user_receiver
 */
#include <iostream>
#include <cstring>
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

    mqd_t mqd = mq_open(MQ_NAME, O_CREAT | O_RDONLY, 0644, &attr);
    if (mqd == (mqd_t)-1) {
        perror("mq_open");
        return 1;
    }

    std::cout << "[user_receiver] waiting for messages..." << std::endl;

    for (int i = 0; i < 5; i++) {
        struct user_msg msg;
        unsigned int     prio = 0;

        ssize_t n = mq_receive(mqd, reinterpret_cast<char *>(&msg),
                               sizeof(msg), &prio);
        if (n < 0) {
            perror("mq_receive");
            break;
        }
        std::cout << "[user_receiver] got seq=" << msg.seq
                  << " data=" << msg.data
                  << " prio=" << prio
                  << " size=" << n << std::endl;
    }

    mq_close(mqd);
    mq_unlink(MQ_NAME);
    std::cout << "[user_receiver] done" << std::endl;
    return 0;
}
