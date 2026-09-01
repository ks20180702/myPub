/* kernel_msg.c - 内核态→用户态消息推送 demo
 *
 * 用 netlink_kernel_create 在内核创建 socket，
 * 内核线程每秒广播一条消息给订阅了 group 1 的用户态进程
 *
 * 编译：make（生成 kernel_msg.ko）
 * 加载：sudo insmod kernel_msg.ko
 */
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/sched.h>
#include <linux/delay.h>
#include <linux/kthread.h>
#include <linux/skbuff.h>
#include <linux/netlink.h>
#include <linux/types.h>
#include <linux/string.h>
#include <net/sock.h>
#include <net/net_namespace.h>
#include "common.h"

#define NETLINK_USER       31          /* 自定义协议号（避免和系统已用号冲突） */
#define BROADCAST_GROUP    1           /* 广播组 ID */
#define SEND_INTERVAL_MS   1000        /* 发送间隔 1 秒 */

/* —— 全局变量（按 g_ 命名规范） —— */
static struct sock        *g_pstNlSk    = NULL;  /* netlink socket */
static struct task_struct *g_pstSender  = NULL;  /* 内核发送线程 */

/* 内核广播一条消息给用户态 */
static int kmsg_broadcast(int seq, int val, const char *data)
{
    struct sk_buff    *skb;
    struct nlmsghdr   *nlh;
    struct kernel_msg *msg;

    skb = nlmsg_new(sizeof(struct kernel_msg), GFP_KERNEL);
    if (!skb) {
        printk(KERN_ERR "kmsg: nlmsg_new fail\n");
        return -ENOMEM;
    }

    nlh = nlmsg_put(skb, 0, 0, NLMSG_DONE, sizeof(struct kernel_msg), 0);
    if (!nlh) {
        kfree_skb(skb);
        return -EMSGSIZE;
    }

    msg = (struct kernel_msg *)nlmsg_data(nlh);
    memset(msg, 0, sizeof(*msg));
    msg->seq        = seq;
    msg->kernel_val = val;
    strncpy(msg->data, data, sizeof(msg->data) - 1);

    /* 广播到 group 1，所有订阅者都会收到 */
    netlink_broadcast(g_pstNlSk, skb, 0, BROADCAST_GROUP, GFP_KERNEL);
    return 0;
}

/* 内核发送线程主循环 */
static int sender_thread(void *data)
{
    int seq = 0;

    while (!kthread_should_stop()) {
        char buf[64];
        int  val = seq * 100;

        snprintf(buf, sizeof(buf), "kernel_event_%d", seq);
        kmsg_broadcast(seq, val, buf);
        printk(KERN_INFO "kmsg: sent seq=%d val=%d\n", seq, val);

        seq++;
        msleep(SEND_INTERVAL_MS);
    }

    return 0;
}

static int __init kmsg_init(void)
{
    struct netlink_kernel_cfg cfg = {
        .input = NULL,                /* 暂不接收用户态发来的消息 */
    };

    g_pstNlSk = netlink_kernel_create(&init_net, NETLINK_USER, &cfg);
    if (!g_pstNlSk) {
        printk(KERN_ERR "kmsg: netlink_kernel_create fail\n");
        return -ENOMEM;
    }

    g_pstSender = kthread_run(sender_thread, NULL, "kmsg_sender");
    if (IS_ERR(g_pstSender)) {
        int ret = PTR_ERR(g_pstSender);
        g_pstSender = NULL;
        netlink_kernel_release(g_pstNlSk);
        g_pstNlSk = NULL;
        return ret;
    }

    printk(KERN_INFO "kmsg: loaded, netlink=%d, group=%d\n",
           NETLINK_USER, BROADCAST_GROUP);
    return 0;
}

static void __exit kmsg_exit(void)
{
    if (g_pstSender)
        kthread_stop(g_pstSender);

    if (g_pstNlSk)
        netlink_kernel_release(g_pstNlSk);

    printk(KERN_INFO "kmsg: unloaded\n");
}

module_init(kmsg_init);
module_exit(kmsg_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("kernelTest");
MODULE_DESCRIPTION("Kernel->User netlink broadcast demo");
