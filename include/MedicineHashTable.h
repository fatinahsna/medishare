#ifndef MEDICINEHASHTABLE_H
#define MEDICINEHASHTABLE_H

#include "Models.h"

// One entry in a bucket chain
struct HashNode {
    int batchID;              // key
    MedicineBatch* batchPtr;  // value: points to the batch in MedicineList
    HashNode* next;
};

class MedicineHashTable {
private:
    HashNode** buckets;       // array of chain heads
    int tableSize;

    // Copying is disabled to avoid double deletion of nodes
    MedicineHashTable(const MedicineHashTable&);
    MedicineHashTable& operator=(const MedicineHashTable&);

public:
    MedicineHashTable(int tableSize);
    ~MedicineHashTable();

    int hashFunction(int batchID);
    bool insert(int batchID, MedicineBatch* batchPtr);
    MedicineBatch* search(int batchID);
    bool remove(int batchID);
};

#endif
