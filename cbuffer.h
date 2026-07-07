#ifndef CBUFFER_H
#define CBUFFER_H

// ==============================================
//
//  Version 2.0, 2026-01-25
//
// ==============================================


#include <pthread.h>

typedef struct {
    void** data;
    int head;
    int tail;
    int capacity;
    int size;
    int closed;
    pthread_mutex_t mtx;
    pthread_cond_t not_full;
    pthread_cond_t not_empty;
} CBuffer;

CBuffer* newbuf(int size);

void add(CBuffer* buf, void* el);

void* get(CBuffer* buf);

void* pop(CBuffer* buf);

int del(CBuffer* buf, void* el);

int count(CBuffer* buf);

void setsize(CBuffer* buf, int n);

int append(CBuffer* buf, CBuffer* buf2);

void destroy(CBuffer* buf);

#endif	// CBUFFER_H