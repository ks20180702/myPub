#include <stdio.h>
#include <time.h>
#include <string.h>
typedef struct pp
{
    unsigned long int ulTime;
}timeType;

void get_time_str(timeType *timeStamp,char *timeStr)
{
    struct tm *timeinfo;

    timeinfo = localtime((time_t *)&(timeStamp->ulTime));

    strftime(timeStr, 32, "%Y-%m-%d %H:%M:%S", timeinfo);
    printf("Current time: %s\n", timeStr);
}

int main() {
    char buffer[32]={0};

    timeType pp;
    // pp.ulTime=time(NULL);
    pp.ulTime=1720792372;

    get_time_str(&pp,buffer);
    printf("time str = %s \r\n",buffer);

    return 0;
}
