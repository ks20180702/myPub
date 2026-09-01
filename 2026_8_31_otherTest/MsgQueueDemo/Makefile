obj-m := kernel_msg.o
KDIR := /lib/modules/$(shell uname -r)/build
PWD  := $(shell pwd)

CXXFLAGS := -Wall -std=c++11

.PHONY: all modules user_sender user_receiver kernel_recv clean

all: modules user_sender user_receiver kernel_recv

modules:
	make -C $(KDIR) M=$(PWD) modules

user_sender: user_mq_sender.cpp
	g++ $(CXXFLAGS) -o user_sender user_mq_sender.cpp -lrt

user_receiver: user_mq_receiver.cpp
	g++ $(CXXFLAGS) -o user_receiver user_mq_receiver.cpp -lrt

kernel_recv: kernel_user_recv.cpp
	g++ $(CXXFLAGS) -o kernel_recv kernel_user_recv.cpp

clean:
	make -C $(KDIR) M=$(PWD) clean
	rm -f user_sender user_receiver kernel_recv
