// kernel_epoll_socket.c
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/net.h>
#include <linux/in.h>
#include <linux/socket.h>
#include <net/sock.h>
#include <linux/eventpoll.h>
#include <linux/fs.h>
#include <linux/wait.h>
#include <linux/kthread.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Your Name");

static struct socket *server_sock;
static struct task_struct *epoll_thread;
static struct eventpoll *ep;

// 内核线程处理 epoll 事件
static int epoll_event_handler(void *arg) {
    struct epoll_event events[10];
    int n, i;

    while (!kthread_should_stop()) {
        // 1. 等待事件（超时 1 秒）
        n = ep_poll(ep, events, 10, 1000);
        if (n <= 0)
            continue;

        // 2. 处理事件
        for (i = 0; i < n; i++) {
            struct socket *sock = events[i].data.ptr;
            if (sock == server_sock) {
                // 新连接到达
                struct socket *client_sock;
                kernel_accept(server_sock, &client_sock, 0);
                
                // 将客户端 Socket 加入 epoll
                struct epoll_event ev = {
                    .events = EPOLLIN | EPOLLET,
                    .data.ptr = client_sock
                };
                ep_ctl_add(ep, client_sock->file, &ev);
            } else {
                // 客户端数据可读
                char buf[256];
                int len = kernel_recv(sock, buf, sizeof(buf), 0);
                if (len > 0) {
                    pr_info("Received: %.*s\n", len, buf);
                    kernel_send(sock, buf, len, 0);  // 回显
                } else {
                    // 客户端断开
                    ep_ctl_del(ep, sock->file);
                    sock_release(sock);
                }
            }
        }
    }
    return 0;
}

// 初始化服务端和 epoll
static int __init kernel_epoll_init(void) {
    struct sockaddr_in addr;
    int err;

    // 1. 创建 TCP Socket
    err = sock_create_kern(&init_net, AF_INET, SOCK_STREAM | SOCK_NONBLOCK, IPPROTO_TCP, &server_sock);
    if (err < 0) {
        pr_err("Socket creation failed: %d\n", err);
        return err;
    }

    // 2. 绑定地址和端口
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(8080);
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    err = kernel_bind(server_sock, (struct sockaddr *)&addr, sizeof(addr));
    if (err < 0) {
        pr_err("Bind failed: %d\n", err);
        goto error;
    }

    // 3. 开始监听
    err = kernel_listen(server_sock, SOMAXCONN);
    if (err < 0) {
        pr_err("Listen failed: %d\n", err);
        goto error;
    }

    // 4. 创建 epoll 实例
    ep = ep_alloc();
    if (!ep) {
        pr_err("epoll creation failed\n");
        goto error;
    }

    // 5. 将服务端 Socket 加入 epoll
    struct epoll_event ev = {
        .events = EPOLLIN | EPOLLET,
        .data.ptr = server_sock
    };
    ep_ctl_add(ep, server_sock->file, &ev);

    // 6. 启动 epoll 事件处理线程
    epoll_thread = kthread_run(epoll_event_handler, NULL, "kernel_epoll");
    if (IS_ERR(epoll_thread)) {
        err = PTR_ERR(epoll_thread);
        pr_err("Thread creation failed: %d\n", err);
        goto error;
    }

    pr_info("Kernel epoll server started on port 8080\n");
    return 0;

error:
    if (server_sock) sock_release(server_sock);
    if (ep) ep_free(ep);
    return err;
}

// 清理资源
static void __exit kernel_epoll_exit(void) {
    if (epoll_thread)
        kthread_stop(epoll_thread);
    if (ep)
        ep_free(ep);
    if (server_sock)
        sock_release(server_sock);
    pr_info("Kernel epoll server stopped\n");
}

module_init(kernel_epoll_init);
module_exit(kernel_epoll_exit);