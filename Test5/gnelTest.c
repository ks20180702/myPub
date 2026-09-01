#include <linux/module.h>
#include <linux/kernel.h>
#include <net/genetlink.h>

// 步骤 1: 定义Netlink家族和属性
enum {
    MY_ATTR_UNSPEC,
    MY_ATTR_MSG,
    __MY_ATTR_MAX,
};
#define MY_ATTR_MAX (__MY_ATTR_MAX - 1)

// 步骤 2: 定义命令
enum {
    MY_CMD_UNSPEC,
    MY_CMD_ECHO,
    __MY_CMD_MAX,
};
#define MY_CMD_MAX (__MY_CMD_MAX - 1)

// Netlink Message Policy
static struct nla_policy my_policy[MY_ATTR_MAX + 1] = {
    [MY_ATTR_MSG] = { .type = NLA_STRING },
};

// 操作定义
static struct genl_family my_genl_family = {
    .hdrsize = 0,
    .name = "MY_GENL_FAMILY",
    .version = 1,
    .maxattr = MY_ATTR_MAX,
};

// 命令处理函数
static int my_echo(struct sk_buff *skb, struct genl_info *info) {
    struct nlattr *na;
    if (info == NULL)
        return -EINVAL;

    na = info->attrs[MY_ATTR_MSG];
    if (na) {
        char *msg = (char *)nla_data(na);
        printk(KERN_INFO "Received message: %s\n", msg);
    } else {
        printk(KERN_INFO "No message received.\n");
    }
    return 0;
}

// 注册操作
static struct genl_ops my_genl_ops[] = {
    {
        .cmd = MY_CMD_ECHO,
        .flags = 0,
        .policy = my_policy,
        .doit = my_echo,
        .dumpit = NULL,
    },
};

// 初始化模块
static int __init my_genetlink_init(void) {
    int ret;
    ret = genl_register_family_with_ops(&my_genl_family, my_genl_ops);
    if (ret)
        printk(KERN_ERR "Failed to register Generic Netlink family\n");
    return ret;
}

// 退出模块
static void __exit my_genetlink_exit(void) {
    genl_unregister_family(&my_genl_family);
}

module_init(my_genetlink_init);
module_exit(my_genetlink_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Your Name");
MODULE_DESCRIPTION("A simple Generic Netlink example");