#include "cbuffer.h"
#include <stdlib.h>

CBuffer* newbuf(int size)
{
    CBuffer* buf = malloc(sizeof(CBuffer));
    if (!buf) return NULL;

    (*buf).data = malloc(size * sizeof(void*));
    if (!(*buf).data) {
        free(buf);
        return NULL;
    }
    (*buf).head = 0;
    (*buf).tail = 0;
    (*buf).capacity = size;
    (*buf).size = 0;
    (*buf).closed = 0;

    pthread_mutex_init(&(*buf).mtx, NULL);
    pthread_cond_init(&(*buf).not_full, NULL);
    pthread_cond_init(&(*buf).not_empty, NULL);
    return buf;
}

void add(CBuffer* buf, void* el)
{
    pthread_mutex_lock(&(*buf).mtx);
    while ((*buf).size >= (*buf).capacity && !(*buf).closed)
    {
        pthread_cond_wait(&(*buf).not_full, &(*buf).mtx);
    }
    if ((*buf).closed)
    {
        pthread_mutex_unlock(&(*buf).mtx);
        return;
    }
    (*buf).data[(*buf).tail] = el;
    (*buf).tail = ((*buf).tail + 1) % (*buf).capacity;
    (*buf).size++;
    pthread_cond_signal(&(*buf).not_empty);
    pthread_mutex_unlock(&(*buf).mtx);
}

void* get(CBuffer* buf)
{   
    pthread_mutex_lock(&(*buf).mtx);
    while ((*buf).size == 0 && !(*buf).closed)
    {
        pthread_cond_wait(&(*buf).not_empty, &(*buf).mtx);
    }
    if ((*buf).size == 0)
    {
        pthread_mutex_unlock(&(*buf).mtx);
        return NULL;
    }
    void* el = (*buf).data[(*buf).head];
    (*buf).head = ((*buf).head + 1) % (*buf).capacity;
    (*buf).size--;
    pthread_cond_broadcast(&(*buf).not_full);
    pthread_mutex_unlock(&(*buf).mtx);
    return el;
}

void* pop(CBuffer* buf)
{
    pthread_mutex_lock(&(*buf).mtx);
    while ((*buf).size == 0 && !(*buf).closed)
    {
        pthread_cond_wait(&(*buf).not_empty, &(*buf).mtx);
    }
    if ((*buf).size == 0)
    {
        pthread_mutex_unlock(&(*buf).mtx);
        return NULL;
    }
    (*buf).tail = ((*buf).tail - 1 + (*buf).capacity) % (*buf).capacity;
    void* el = (*buf).data[(*buf).tail];
    (*buf).size--;
    pthread_cond_broadcast(&(*buf).not_full);
    pthread_mutex_unlock(&(*buf).mtx);
    return el;
}

int del(CBuffer* buf, void* el)
{
    pthread_mutex_lock(&(*buf).mtx);
    int found_idx = -1;
    for (int i = 0; i < (*buf).size; i++)
    {
        int physical_idx = ((*buf).head + i) % (*buf).capacity;
        
        if ((*buf).data[physical_idx] == el)
        {
            found_idx = i; 
            break;
        }
    }
    if (found_idx != -1)
    {
        for (int j = found_idx; j < (*buf).size - 1; j++)
        {
            int current = ((*buf).head + j) % (*buf).capacity;
            int next = ((*buf).head + j + 1) % (*buf).capacity;
            (*buf).data[current] = (*buf).data[next];
        }

        (*buf).tail = ((*buf).tail - 1 + (*buf).capacity) % (*buf).capacity;
        (*buf).size--;

        pthread_cond_broadcast(&(*buf).not_full);
        pthread_mutex_unlock(&(*buf).mtx);
        return 1;
    }
    pthread_mutex_unlock(&(*buf).mtx);
    return 0;
}
int count(CBuffer* buf)
{
    pthread_mutex_lock(&(*buf).mtx);
    int s = (*buf).size;
    pthread_mutex_unlock(&(*buf).mtx);
    return s;
}

void setsize(CBuffer* buf, int n)
{
    pthread_mutex_lock(&buf->mtx);

    if (buf->closed)
    {
        pthread_mutex_unlock(&buf->mtx);
        return;
    }

    while (buf->size > n)
    {
        buf->head = (buf->head + 1) % buf->capacity;
        buf->size--;
    }

    void** new_data = malloc(n * sizeof(void*));
    if (!new_data)
    {
        pthread_mutex_unlock(&buf->mtx);
        return;
    }

    for (int i = 0; i < buf->size; i++)
    {
        int physical_idx = (buf->head + i) % buf->capacity;
        new_data[i] = buf->data[physical_idx];
    }

    free(buf->data);
    buf->data = new_data;
    buf->head = 0;
    buf->tail = buf->size;
    buf->capacity = n;

    pthread_cond_broadcast(&buf->not_full);
    pthread_cond_broadcast(&buf->not_empty);
    
    pthread_mutex_unlock(&buf->mtx);
}

int append(CBuffer* buf, CBuffer* buf2)
{
    if (buf < buf2) {
        pthread_mutex_lock(&buf->mtx);
        pthread_mutex_lock(&buf2->mtx);
    } else {
        pthread_mutex_lock(&buf2->mtx);
        pthread_mutex_lock(&buf->mtx);
    }
    if ((*buf).closed) {
        pthread_mutex_unlock(&(*buf2).mtx);
        pthread_mutex_unlock(&(*buf).mtx);
        return 0;
    }
    int free_space = (*buf).capacity - (*buf).size;

    if (free_space <= 0 || (*buf2).size == 0)
    {
        pthread_mutex_unlock(&(*buf2).mtx);
        pthread_mutex_unlock(&(*buf).mtx);
        return 0;
    }
    int n;
    if (free_space < (*buf2).size)
    {
        n = free_space;
    } else
    {
        n = (*buf2).size;
    }
    for (int i = 0; i < n; i++)
    {
        void* el = (*buf2).data[(*buf2).head];
        (*buf2).head = ((*buf2).head + 1) % (*buf2).capacity;
        (*buf2).size--;

        (*buf).data[(*buf).tail] = el;
        (*buf).tail = ((*buf).tail + 1) % (*buf).capacity;
        (*buf).size++;
    }
    if (n > 0) {
        pthread_cond_broadcast(&(*buf).not_empty);
        pthread_cond_broadcast(&(*buf2).not_full);
    }
    pthread_mutex_unlock(&(*buf2).mtx);
    pthread_mutex_unlock(&(*buf).mtx);
    return n;
}

void destroy(CBuffer* buf)
{
    if (!buf) return;
    pthread_mutex_lock(&(*buf).mtx);
    (*buf).closed = 1;
    pthread_cond_broadcast(&(*buf).not_empty);
    pthread_cond_broadcast(&(*buf).not_full);
    pthread_mutex_unlock(&(*buf).mtx);

    pthread_mutex_destroy(&(*buf).mtx);
    pthread_cond_destroy(&(*buf).not_empty);
    pthread_cond_destroy(&(*buf).not_full);

    free((*buf).data);
    free(buf);
}