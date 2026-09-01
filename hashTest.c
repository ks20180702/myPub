#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define UCHAR unsigned char
#define UINT unsigned int

#define TABLE_SIZE 100

typedef struct HashTestNode
{
    UCHAR ucKey;
    UINT uiValue;
    struct KsNode *pstNext;
} KsNode;

typedef struct HashTestTable
{
    KsNode *pstTable[TABLE_SIZE];
} KsTable;

KsTable g_stTable;

UINT ks_Hash(const UCHAR ucInput)
{
    return (UINT)(ucInput)%20;
}

KsNode *ks_FindHash(const UCHAR ucInput)
{
    KsNode *pstTemp;

    pstTemp = g_stTable.pstTable[ks_Hash(ucInput)];
    /* 找寻冲突上的其他节点*/
    while (1)
    {
        if (NULL == pstTemp)
        {
            printf("not find \n");
            return NULL;
        }

        if (ucInput == pstTemp->ucKey)
        {
            return pstTemp;
        }
        pstTemp = pstTemp->pstNext;
    }
}

void ks_AddUpdateHash(const UCHAR ucInputKey, const UINT uiInputValue)
{
    KsNode *pstTempNode;  /* 可往后增加的节点*/
    KsNode *pstAddNode;  /*新增节点*/
    pstTempNode = ks_FindHash(ucInputKey);

    /* 找到，则更新*/
    if (NULL != pstTempNode)
    {
        pstTempNode->uiValue = uiInputValue;
        printf("update node \n");
        return;
    }

    pstAddNode = (KsNode *)malloc(sizeof(KsNode));
    pstAddNode->ucKey = ucInputKey;
    pstAddNode->uiValue = uiInputValue;

    /* 节点无冲突，则添加*/
    pstTempNode = g_stTable.pstTable[ks_Hash(ucInputKey)];
    if (NULL == pstTempNode)
    {
        pstAddNode->pstNext = NULL;
        g_stTable.pstTable[ks_Hash(ucInputKey)] = pstAddNode;
        printf("new node add\n");
        return;
    }
    /* 节点有冲突，头插*/
    pstAddNode->pstNext = pstTempNode;
    g_stTable.pstTable[ks_Hash(ucInputKey)] = pstAddNode;
    printf("add node to node\n");
}

void ks_PrintHashData()
{
    UINT uiIndex;
    KsNode *pstTempNode;

    for (uiIndex = 0; uiIndex < 20; uiIndex++)
    {
        printf("uiIndex = %u data : \n", uiIndex);
        pstTempNode = g_stTable.pstTable[ks_Hash(uiIndex)];
        if (NULL == pstTempNode)
        {
            continue;
        }
        /* 输出对应的一系列值*/
        while (1)
        {
            printf("key = %u,value = %u ",pstTempNode->ucKey, pstTempNode->uiValue);

            pstTempNode = pstTempNode->pstNext;
            if (NULL == pstTempNode)
            {
                break;
            }
        }
        printf("\n");
    }
}

int main()
{
    UINT uiIndex;

    for (uiIndex = 0; uiIndex < 100; uiIndex++)
    {
        ks_AddUpdateHash(uiIndex, uiIndex);
    }
    ks_PrintHashData();

    return 0;
}
