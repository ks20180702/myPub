#include <stdio.h>
#include <arpa/inet.h>

int main() {
    unsigned int hostInteger = 789;
    unsigned int networkInteger = htons(hostInteger);
    printf("Host integer: %u\n", hostInteger);
    printf("Network integer: %u\n", networkInteger);

    return 0;
}