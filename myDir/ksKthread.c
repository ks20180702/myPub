#include <linux/init.h>
#include <linux/module.h>
#include <linux/delay.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Your Name");
MODULE_DESCRIPTION("A simple Hello World module");


static int __init hello_init(void){

    printk(KERN_ERR,"hello \n");

    return 0;
}

static void __exit hello_exit(void){

    printk(KERN_ERR,"exit \n");
}


module_init(hello_init);
module_exit(hello_exit);

