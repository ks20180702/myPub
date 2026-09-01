#include <sys/types.h>
#include <sys/event.h>
#include <sys/time.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main() {
    int kq = kqueue();
    if (kq == -1) {
        perror("kqueue");
        exit(EXIT_FAILURE);
    }

    int fd = open("somefile.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd == -1) {
        perror("open");
        close(kq);
        exit(EXIT_FAILURE);
    }

    struct kevent change;
    EV_SET(&change, fd, EVFILT_WRITE, EV_ADD, 0, 0, NULL);

    if (kevent(kq, &change, 1, NULL, 0, NULL) == -1) {
        perror("kevent");
        close(fd);
        close(kq);
        exit(EXIT_FAILURE);
    }

    struct kevent events[64];

    while (1) {
        int nev = kevent(kq, NULL, 0, events, 64, NULL);
        if (nev == -1) {
            perror("kevent");
            close(fd);
            close(kq);
            exit(EXIT_FAILURE);
        }

        for (int i = 0; i < nev; i++) {
            if (events[i].filter == EVFILT_WRITE) {
                const char *message = "Hello, World!";
                ssize_t written = write((int)events[i].ident, message, strlen(message));
                if (written == -1) {
                    perror("write");
                } else {
                    printf("Wrote %zd bytes to file descriptor %lu\n", written, events[i].ident);
                }
                close(fd);  // 写一次后关闭文件描述符，结束循环
                close(kq);
                return 0;
            }
        }
    }

    close(fd);
    close(kq);
    return 0;
}
