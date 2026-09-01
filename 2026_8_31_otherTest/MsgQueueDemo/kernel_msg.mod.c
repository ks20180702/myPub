#include <linux/module.h>
#include <linux/vermagic.h>
#include <linux/compiler.h>

MODULE_INFO(vermagic, VERMAGIC_STRING);
MODULE_INFO(name, KBUILD_MODNAME);

__visible struct module __this_module
__attribute__((section(".gnu.linkonce.this_module"))) = {
	.name = KBUILD_MODNAME,
	.init = init_module,
#ifdef CONFIG_MODULE_UNLOAD
	.exit = cleanup_module,
#endif
	.arch = MODULE_ARCH_INIT,
};

#ifdef CONFIG_RETPOLINE
MODULE_INFO(retpoline, "Y");
#endif

static const struct modversion_info ____versions[]
__used
__attribute__((section("__versions"))) = {
	{ 0x7ef2b274, __VMLINUX_SYMBOL_STR(module_layout) },
	{ 0xacffc96d, __VMLINUX_SYMBOL_STR(kthread_stop) },
	{ 0xb22dbc6a, __VMLINUX_SYMBOL_STR(netlink_kernel_release) },
	{ 0x803c773f, __VMLINUX_SYMBOL_STR(wake_up_process) },
	{ 0x73e8f1a8, __VMLINUX_SYMBOL_STR(kthread_create_on_node) },
	{ 0x382e0832, __VMLINUX_SYMBOL_STR(__netlink_kernel_create) },
	{ 0xd0b774b4, __VMLINUX_SYMBOL_STR(init_net) },
	{ 0x5aa2bb84, __VMLINUX_SYMBOL_STR(netlink_broadcast) },
	{ 0x9166fada, __VMLINUX_SYMBOL_STR(strncpy) },
	{ 0x2e303fb3, __VMLINUX_SYMBOL_STR(__nlmsg_put) },
	{ 0xdb7305a1, __VMLINUX_SYMBOL_STR(__stack_chk_fail) },
	{ 0xf9a482f9, __VMLINUX_SYMBOL_STR(msleep) },
	{ 0x27e1a049, __VMLINUX_SYMBOL_STR(printk) },
	{ 0xa803ac3a, __VMLINUX_SYMBOL_STR(kfree_skb) },
	{ 0xab4b109, __VMLINUX_SYMBOL_STR(__alloc_skb) },
	{ 0x28318305, __VMLINUX_SYMBOL_STR(snprintf) },
	{ 0xb3f7646e, __VMLINUX_SYMBOL_STR(kthread_should_stop) },
	{ 0xbdfb6dbb, __VMLINUX_SYMBOL_STR(__fentry__) },
};

static const char __module_depends[]
__used
__attribute__((section(".modinfo"))) =
"depends=";


MODULE_INFO(srcversion, "E1E97231BE1739F1D95F9A9");
