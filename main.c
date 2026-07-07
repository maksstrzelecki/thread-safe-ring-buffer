// ==============================================
//
//  Example test
//
// ==============================================

#include "cbuffer.h"
#include <stdio.h>

#define CAPACITY 10

int a = 1, b = 2, c = 3;

void* task1(void* buf)
{
    CBuffer* buffer = (CBuffer*)buf;
    add(buffer, &a);
    add(buffer, &b);
    int* el = pop(buffer);
    printf("%d\n", *el);
    return NULL;
}

void* task2(void* buf)
{
    CBuffer* buffer = (CBuffer*)buf;
    int* el = get(buffer);
    printf("%d\n", *el);
    add(buffer, &c);
    return NULL;
}

void* task3(void* buf)
{
    CBuffer* buffer = (CBuffer*)buf;
    if (del(buffer, &a))
    {
        for (int i = 0; i < count(buffer); i++)
        {
            printf("%d ", *(int*)buffer->data[i]);
        }
        printf("\n");
    }
    return NULL;
}

int main()
{
    pthread_t th1, th2, th3;
    
    CBuffer* buffer = newbuf(CAPACITY);

    pthread_create(&th1, NULL, task1, buffer);
    pthread_create(&th2, NULL, task2, buffer);
    pthread_create(&th3, NULL, task3, buffer);

    pthread_join(th1, NULL);
    pthread_join(th2, NULL);
    pthread_join(th3, NULL);

    destroy(buffer);
    return 0;
}
