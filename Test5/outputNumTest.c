#include <stdio.h>

enum Day {
    SUNDAY,
    MONDAY,
    TUESDAY,
    WEDNESDAY,
    THURSDAY,
    FRIDAY,
    SATURDAY
};

int main() {
    unsigned int value = 0;
    unsigned long long valueLong=1024;

    enum Day thisDay=TUESDAY;

    unsigned char myChar;

    myChar=(unsigned char)value;
    if(0 == myChar)
    {
        printf("value in hex with prefix (lowercase): %#X\n", thisDay);
    }
    else{
        printf(" no ");
    }
    printf("value in hex with prefix (lowercase): %u\n", myChar);
    
    return 0;
}