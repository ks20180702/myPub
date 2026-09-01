#include <stdio.h>
#include <string.h>

typedef struct tagMyTest
{
    unsigned char macAddr[12];
    unsigned short usRsv;
    unsigned int id;
}MY_TEST_S;

typedef struct tagMyTest2
{
    unsigned char macAddr[6];
    unsigned char macAddr2[8];
    unsigned char macAddr3[36+1];
    unsigned int id;
    unsigned char usRsv;
    unsigned char aucRsv[64];
}MY_TEST_2_S;

int main()
{
    MY_TEST_2_S *tt2;
    unsigned char buf[120]="jjjj\0jjjjjjjjjjjjjjjjjjjjjjjjjjjj";
    tt2=(MY_TEST_2_S *)buf;

    printf("sizeof = %ld\n",sizeof(tt2->macAddr));
    printf("macAddr = %s\n",tt2->macAddr);
    return 0;
}

/*
    MY_TEST_S t1[3],t2[3];

    
    memset(&t1,0,60);
    memset(&t2,0,60);
    for(int i=0;i<3;i++)
    {
        t1[i].id=100;
        memset(t1[i].macAddr,0,12);
        memcpy(t1[i].macAddr,"nihao",6);
        t1[i].usRsv=20;
    }

    for(int i=0;i<3;i++)
    {
        t2[i].id=100;
        memset(t2[i].macAddr,0,12);
        memcpy(t2[i].macAddr,"nihao",6);
        t2[i].usRsv=20; 
    }
    
    printf("\nt1 cmp t2 = %d , len =%ld\n",memcmp((unsigned char*)t1,(unsigned char*)t2,sizeof(MY_TEST_S)*3),sizeof(MY_TEST_S)*3);
    
*/