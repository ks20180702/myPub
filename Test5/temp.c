#include <stdio.h>
#include <string.h>
#define VOID(p) ((const void *)(p))
 
typedef struct ipAddrTest
{
unsigned int ip1;
unsigned int ip2;
unsigned int ip3;
unsigned int ip4;
}ipAddrTest_S;
 
int main()
{
    
    ipAddrTest_S myIp;
    memset(&myIp,0,sizeof(myIp));

    myIp.ip2=0xffffffff;
    // memset(&(myIp.ip2),0xff,sizeof(unsigned int));

    printf("p1 = %x,p2 = %x,p3 = %x,p4 = %x",
           myIp.ip1, myIp.ip2, myIp.ip3, myIp.ip4);
}

