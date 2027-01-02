#include "MedicineHashTable.h"

// Creates an empty table with the given number of buckets
MedicineHashTable::MedicineHashTable(int size) {
    if (size <= 0) {
        size = 101;   // default if the size is invalid
    }
    tableSize = size;
    buckets = new HashNode*[tableSize];
    for (int i = 0; i < tableSize; i++) {
        buckets[i] = NULL;
    }
}

// Deletes every node in every chain, then the bucket array
MedicineHashTable::~MedicineHashTable() {
    for (int i = 0; i < tableSize; i++) {
        HashNode* current = buckets[i];
        while (current != NULL) {
            HashNode* toDelete = current;
            current = current->next;
            delete toDelete;   // deletes the node only, not the batch
        }
    }
    delete[] buckets;
}

// Returns the bucket index for the key (batchID mod tableSize)
int MedicineHashTable::hashFunction(int batchID) {
    int index = batchID % tableSize;
    if (index < 0) {
        index += tableSize;   // keeps the index valid for negative IDs
    }
    return index;
}

// Inserts a new entry at the front of its bucket chain
bool MedicineHashTable::insert(int batchID, MedicineBatch* batchPtr) {
    if (batchPtr == NULL) {
        return false;
    }
    if (search(batchID) != NULL) {
        return false;   // duplicate key
    }

    int index = hashFunction(batchID);

    HashNode* newNode = new HashNode;
    newNode->batchID = batchID;
    newNode->batchPtr = batchPtr;
    newNode->next = buckets[index];
    buckets[index] = newNode;
    return true;
}

// Walks the chain of the matching bucket. Average O(1)
MedicineBatch* MedicineHashTable::search(int batchID) {
    int index = hashFunction(batchID);
    HashNode* current = buckets[index];

    while (current != NULL) {
        if (current->batchID == batchID) {
            return current->batchPtr;
        }
        current = current->next;
    }
    return NULL;
}

// Unlinks and deletes the node with the given key
bool MedicineHashTable::remove(int batchID) {
    int index = hashFunction(batchID);
    HashNode* current = buckets[index];
    HashNode* previous = NULL;

    while (current != NULL) {
        if (current->batchID == batchID) {
            if (previous == NULL) {
                buckets[index] = current->next;   // removing the head
            } else {
                previous->next = current->next;
            }
            delete current;
            return true;
        }
        previous = current;
        current = current->next;
    }
    return false;   // key not found
}
