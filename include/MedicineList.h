#ifndef MEDICINELIST_H
#define MEDICINELIST_H
#include <string>
#include "Models.h"
using namespace std;

class MedicineList
{
private:
    struct Node
    {
        MedicineBatch item;
        Node *next;
    };

    Node *headPtr;
    int itemCount;

    // Merge Sort
    Node* mergeSort(Node *start);
    Node* merge(Node *left, Node *right);
    Node* split(Node *start);

    friend class FileManager;
    friend class Menu;

public:
    MedicineList();
    ~MedicineList();

    MedicineList(const MedicineList&) = delete;
    MedicineList& operator=(const MedicineList&) = delete;

    bool addBatch(MedicineBatch batch);
    bool editBatch(int batchID, MedicineBatch updated);
    bool deleteBatch(int batchID);
    bool verifyBatch(int batchID, bool approved, string medicineRemarks);
    bool allocate(int batchID, int quantity);
    int markExpired(string todayDate);
    bool disposeBatch(int batchID, string method);

    MedicineBatch* searchByName(string keyword);
    void sortByExpiry();

    void displayNearExpiry(int days, string todayDate);
    void display();
    int getSize();
    bool isEmpty();
};

#endif
