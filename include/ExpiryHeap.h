#ifndef EXPIRYHEAP_H
#define EXPIRYHEAP_H

#include "Models.h"

// Min-heap of Available batches: the earliest expiry date is at the root
class ExpiryHeap {
public:
    ExpiryHeap(int capacity);
    ~ExpiryHeap();
    ExpiryHeap(const ExpiryHeap&) = delete;             // prevents double free
    ExpiryHeap& operator=(const ExpiryHeap&) = delete;

    bool insert(MedicineBatch batch);
    MedicineBatch extractMin();
    MedicineBatch peekMin();
    bool isEmpty();
    int getSize();

private:
    MedicineBatch* items;   // complete binary tree stored level by level
    int capacity;
    int size;

    void heapifyUp(int index);
    void heapifyDown(int index);
    void swapItems(int a, int b);
};

#endif
