obj-m := ser.o
ser-objs := newServerQQ.o   # 链接多个 .o 文件生成 ser.ko

ccflags-y := -I$(PWD)/../include  # 引用上一级目录的 include 文件夹

KDIR := /lib/modules/$(shell uname -r)/build
PWD := $(shell pwd)

all:
	make -C $(KDIR) M=$(PWD) modules

clean:
	make -C $(KDIR) M=$(PWD) clean