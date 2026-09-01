#include <stddef.h>
#include <stdio.h>
#include <string.h>

size_t strlcpy(char *dst, const char *src, size_t dstsize) {
    const char *src_start = src;
    size_t dstsize_orig = dstsize;

    // 如果目标缓冲区大小大于零
    if (dstsize > 0) {
        // 拷贝直到目标缓冲区满或者源字符串达到结束符
        while (--dstsize > 0 && *src) {
            *dst++ = *src++;
        }
        *dst = '\0';
    }

    // 如果目标缓冲区大小为0, 无法往其中拷贝任何内容
    if (dstsize_orig == 0) {
        if(*src) {
            // 泄漏尺寸
            while(*src++) {};
        }
        return (size_t)(src - src_start - 1);
    }

    // 已经拷贝完成的部分按从src返回的total length
    return (size_t)(src - src_start);
}

unsigned long setLosReason(unsigned int uiLen,char *pcData)
{
    printf("reason = %lu\r\n",strlcpy(pcData,"ni hao 1",uiLen));

    return 0;
    // strlcpy(pcData,"ni hao 2  ew",uiLen);
}
int main()
{
    unsigned int uiLen;

    unsigned char pcData[128]={0};

    uiLen=128;
    setLosReason(uiLen,pcData);

    printf("reason = %s\r\n",pcData);
    return 0;
}