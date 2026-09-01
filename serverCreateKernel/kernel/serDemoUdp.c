#include <linux/module.h>
#include <linux/net.h>
#include <linux/udp.h>
#include <linux/poll.h>
#include <linux/eventpoll.h>
#include <linux/kthread.h>

static struct socket *udp_sock;
static struct task_struct *epoll_thread;

// 自定义 epoll_wait（简化版）
static int my_epoll_wait(struct eventpoll *ep, struct epoll_event *events, int maxevents, int timeout) {
    int cnt = 0;
    wait_queue_head_t *wq = &ep->wq;

    // 模拟等待事件（实际需遍历 epoll 就绪队列）
    if (wait_event_interruptible_timeout(*wq, false, msecs_to_jiffies(timeout)) == 0) {
        return 0; // 超时
    }

    // 检查 socket 可读状态（简化逻辑）
    if (!skb_queue_empty(&udp_sock->sk->sk_receive_queue)) {
        events[cnt].events = EPOLLIN;
        events[cnt].data.ptr = udp_sock;
        cnt++;
    }
    return cnt;
}

// epoll 事件循环线程
static int epoll_loop(void *data) {
    struct eventpoll *ep = (struct eventpoll *)data;

    while (!kthread_should_stop()) {
        struct epoll_event events[10];
        int n = my_epoll_wait(ep, events, 10, 1000);

        for (int i = 0; i < n; i++) {
            if (events[i].events & EPOLLIN) {
                char buf[1024];
                struct msghdr hdr;
                struct kvec iov = { .iov_base = buf, .iov_len = sizeof(buf) };

                int len = kernel_recvmsg(udp_sock, &hdr, &iov, 1, iov.iov_len, MSG_DONTWAIT);
                if (len > 0) {
                    printk(KERN_INFO "UDP Data: %.*s\n", len, buf);
                }
            }
        }
    }
    return 0;
}

static int __init udp_epoll_init(void) {
    int err;
    struct eventpoll *ep;

    // 创建 UDP socket
    err = sock_create_kern(&init_net, AF_INET, SOCK_DGRAM, IPPROTO_UDP, &udp_sock);
    if (err < 0) return err;

    // 绑定端口
    struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_port = htons(12345),
        .sin_addr.s_addr = htonl(INADDR_ANY),
    };
    err = kernel_bind(udp_sock, (struct sockaddr *)&addr, sizeof(addr));
    if (err < 0) goto out;

    // 初始化 epoll
    ep = kzalloc(sizeof(*ep), GFP_KERNEL);
    init_waitqueue_head(&ep->wq);

    // 启动事件循环线程
    epoll_thread = kthread_run(epoll_loop, ep, "udp_epoll");
    if (IS_ERR(epoll_thread)) {
        err = PTR_ERR(epoll_thread);
        goto free_ep;
    }

    return 0;

free_ep:
    kfree(ep);
out:
    sock_release(udp_sock);
    return err;
}

static void __exit udp_epoll_exit(void) {
    if (epoll_thread)
        kthread_stop(epoll_thread);
    if (udp_sock)
        sock_release(udp_sock);
}

module_init(udp_epoll_init);
module_exit(udp_epoll_exit);
MODULE_LICENSE("GPL");