# Thread-Safe Circular Buffer in C

A thread-safe circular buffer implementation written in C using POSIX threads (`pthread`).

The buffer provides a fixed-size FIFO queue with support for concurrent producers and consumers. Synchronization is handled internally using mutexes and condition variables.

## Features

* Circular buffer implementation
* Thread-safe operations
* Blocking producer-consumer synchronization
* Support for generic data using `void*`
* Dynamic resizing
* Element removal
* Buffer-to-buffer transfer
* Safe shutdown mechanism

## Implementation Details

The buffer uses:

* `pthread_mutex_t` for mutual exclusion
* `pthread_cond_t` for blocking when:

  * the buffer is full (`not_full`)
  * the buffer is empty (`not_empty`)

The implementation follows the producer-consumer pattern:

```
Producer
   |
   | add()
   v
+----------------+
| Circular Buffer|
+----------------+
   ^
   |
 get()

Consumer
```

## Data Structure

The buffer stores generic pointers:

```c
typedef struct {
    void** data;
    int head;
    int tail;
    int size;
    int capacity;
    int closed;

    pthread_mutex_t mtx;
    pthread_cond_t not_full;
    pthread_cond_t not_empty;

} CBuffer;
```

Because the buffer stores `void*`, it can be used with any data type.

Example:

```c
int value = 42;
add(buffer, &value);
```

---

# API

## Create a buffer

```c
CBuffer* newbuf(int size);
```

Creates a new circular buffer with the specified capacity.

Returns:

* Pointer to a new buffer on success
* `NULL` if memory allocation fails

---

## Add an element

```c
void add(CBuffer* buf, void* element);
```

Adds an element to the buffer.

If the buffer is full, the calling thread waits until space becomes available.

---

## Get an element

```c
void* get(CBuffer* buf);
```

Removes and returns the oldest element (FIFO).

If the buffer is empty, the calling thread waits until an element is available.

---

## Pop an element

```c
void* pop(CBuffer* buf);
```

Removes and returns the newest element (LIFO).

---

## Remove a specific element

```c
int del(CBuffer* buf, void* element);
```

Searches for an element by pointer and removes it.

Returns:

* `1` if the element was found and removed
* `0` otherwise

---

## Get current size

```c
int count(CBuffer* buf);
```

Returns the current number of stored elements.

---

## Change capacity

```c
void setsize(CBuffer* buf, int new_size);
```

Changes the buffer capacity.

If the new size is smaller than the current number of elements, the oldest elements are removed.

---

## Append another buffer

```c
int append(CBuffer* destination, CBuffer* source);
```

Transfers elements from one buffer to another.

The operation is thread-safe and locks both buffers safely to avoid deadlocks.

Returns the number of transferred elements.

---

## Destroy buffer

```c
void destroy(CBuffer* buf);
```

Safely closes and frees all resources.

Waiting threads are notified before destruction.

---

# Example Usage

```c
#include "cbuffer.h"

int main()
{
    CBuffer* buffer = newbuf(10);

    int value = 100;

    add(buffer, &value);

    int* result = get(buffer);

    printf("%d\n", *result);

    destroy(buffer);

    return 0;
}
```

---

# Thread Safety Example

Multiple threads can safely access the same buffer:

```c
pthread_create(&producer, NULL, producer_function, buffer);
pthread_create(&consumer, NULL, consumer_function, buffer);
```

The buffer automatically handles synchronization.

---

# Complexity

| Operation      | Complexity |
| -------------- | ---------- |
| Add            | O(1)       |
| Get            | O(1)       |
| Pop            | O(1)       |
| Count          | O(1)       |
| Delete element | O(n)       |
| Append buffers | O(n)       |

---

# Design Goals

This project was created to demonstrate:

* Low-level memory management in C
* Synchronization primitives
* Producer-consumer concurrency pattern
* Safe resource management
* Generic data structures

---

# Possible Improvements

* Add timeout versions of blocking operations
* Add iterator support
* Add error codes instead of silent failures
* Add unit tests
* Add support for dynamic automatic growth
* Improve API documentation using Doxygen

---

# Requirements

* C compiler (`gcc`, `clang`)
* POSIX threads support

Compile:

```bash
gcc *.c -pthread -o cbuffer
```

---

# License

MIT License
