#include "ExpiryHeap.h"
#include <stdexcept>
using namespace std;

ExpiryHeap::ExpiryHeap(int capacity) : items(nullptr), capacity(capacity), size(0) {
    if (capacity <= 0)
        throw invalid_argument("Heap capacity must be greater than 0.");
    items = new MedicineBatch[capacity];
}

ExpiryHeap::~ExpiryHeap() {
    delete[] items;
}

bool ExpiryHeap::insert(MedicineBatch batch) {
    if (size == capacity || batch.medicineStatus != "Available")
        return false;

    items[size] = batch;    // add at the next free position
    heapifyUp(size);
    size++;
    return true;
}

MedicineBatch ExpiryHeap::extractMin() {
    if (isEmpty())
        throw runtime_error("Heap is empty. No batch to extract.");

    MedicineBatch earliest = items[0];
    size--;
    if (size > 0) {
        items[0] = items[size];   // move the last batch to the root
        heapifyDown(0);
    }
    return earliest;
}

MedicineBatch ExpiryHeap::peekMin() {
    if (isEmpty())
        throw runtime_error("Heap is empty. No batch to peek.");
    return items[0];
}

bool ExpiryHeap::isEmpty() { return size == 0; }

int ExpiryHeap::getSize() { return size; }

// Move a batch up while it expires earlier than its parent
void ExpiryHeap::heapifyUp(int index) {
    while (index > 0) {
        int parent = (index - 1) / 2;
        if (items[index].expiryDate >= items[parent].expiryDate)
            break;
        swapItems(index, parent);
        index = parent;
    }
}

// Move a batch down while a child expires earlier than it does
void ExpiryHeap::heapifyDown(int index) {
    while (true) {
        int left = 2 * index + 1;
        int right = 2 * index + 2;
        int smallest = index;

        if (left < size && items[left].expiryDate < items[smallest].expiryDate)
            smallest = left;
        if (right < size && items[right].expiryDate < items[smallest].expiryDate)
            smallest = right;
        if (smallest == index)
            break;

        swapItems(index, smallest);
        index = smallest;
    }
}

void ExpiryHeap::swapItems(int a, int b) {
    MedicineBatch temp = items[a];
    items[a] = items[b];
    items[b] = temp;
}
