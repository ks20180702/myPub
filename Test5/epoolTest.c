#include <sys/epoll.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main() {
    int epfd = epoll_create1(0);
    if (epfd == -1) {
        perror("epoll_create1");
        exit(EXIT_FAILURE);
    }

    int fd = open("somefile.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd == -1) {
        perror("open");
        close(epfd);
        exit(EXIT_FAILURE);
    }

    struct epoll_event event;
    event.events = EPOLLOUT;
    event.data.fd = fd;

    if (epoll_ctl(epfd, EPOLL_CTL_ADD, fd, &event) == -1) {
        perror("epoll_ctl++");
        close(fd);
        close(epfd);
        exit(EXIT_FAILURE);
    }

    struct epoll_event events[10];

    while (1) {
        int nfds = epoll_wait(epfd, events, 10, -1);
        if (nfds == -1) {
            perror("epoll_wait");
            close(fd);
            close(epfd);
            exit(EXIT_FAILURE);
        }

        for (int i = 0; i < nfds; i++) {
            if (events[i].events & EPOLLOUT) {
                printf("File descriptor %d is ready for writing\n", events[i].data.fd);
                // 在此进行写操作
                const char *message = "Hello, World!";
                ssize_t written = write(events[i].data.fd, message, strlen(message));
                if (written == -1) {
                    perror("write");
                } else {
                    printf("Wrote %zd bytes to file descriptor %d\n", written, events[i].data.fd);
                }
                close(events[i].data.fd);  // 写一次后关闭文件描述符，结束循环
                close(epfd);
                return 0;
            }
        }
    }

    close(fd);
    close(epfd);
    return 0;
}