消息队列 demo
==============

【1】用户态 ↔ 用户态通信（POSIX 消息队列）
   sender：user_sender   → 用 mq_open + mq_send 发消息
   receiver：user_receiver → 用 mq_receive 接消息

【2】内核态 → 用户态通信（netlink broadcast）
   内核模块：kernel_msg.ko → 内核线程每秒广播一条消息到 group 1
   用户态：kernel_recv    → 加入 group 1，循环接收

【编译】
   make
   产物：kernel_msg.ko、user_sender、user_receiver、kernel_recv

【测试：用户↔用户】
   # 终端 1：先启动 receiver
   ./user_receiver
   # 终端 2：再启动 sender
   ./user_sender

【测试：内核→用户】
   # 终端 1：加载内核模块
   sudo insmod kernel_msg.ko
   # 终端 2：用户态订阅
   ./kernel_recv
   # 看内核侧日志
   dmesg | tail

【清理】
   sudo rmmod kernel_msg
   make clean
