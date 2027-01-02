#include "MedicineList.h"
#include <iostream>
#include <ctime>
#include <cstdio>
using namespace std;

//today's date
static string getTodayDate()
{
    time_t ct=time(0);
    char buffer[11];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d", localtime(&ct));
    return string(buffer);
}

//days to expiry
static long dateToDays(string date)
{
    int year, month, day;
    if (sscanf(date.c_str(), "%d-%d-%d", &year, &month, &day) != 3
        || month < 1 || month > 12)
        return -1;   // wrong format

    int monthDays[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    // days in all previous years, plus one for each leap year
    int y = year - 1;
    long total = y * 365L + y / 4 - y / 100 + y / 400;

    // days in the previous months of this year
    for (int i = 0; i < month - 1; i++)
        total += monthDays[i];

    // add 29 February if this year is a leap year and it has passed
    bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    if (leap && month > 2)
        total++;

    return total + day;
}

//1. constructor
MedicineList::MedicineList()
{
    headPtr = NULL;
    itemCount = 0;
}

//2. Destructor
MedicineList::~MedicineList()
{
    Node *current = headPtr;

    while (current != nullptr)
    {
        Node *temp = current;
        current = current->next;
        delete temp;
    }

    headPtr = nullptr;
    itemCount = 0;
}

//3. Add medicine batch
bool MedicineList::addBatch(MedicineBatch batch)
{

    if (batch.quantity <= 0 ||
        batch.medicineName.empty() ||
        batch.batchNumber.empty())
    {
        return false;
    }

    if (batch.expiryDate < getTodayDate())
    {
        return false;
    }

    Node *cur = headPtr;
    while (cur != NULL)
    {
        if (cur->item.batchID == batch.batchID)
            return false;   // same ID

        if (cur->item.medicineName == batch.medicineName &&
            cur->item.batchNumber == batch.batchNumber &&
            cur->item.expiryDate == batch.expiryDate)
            return false;   // same medicine batch

        cur = cur->next;
    }

    batch.medicineStatus = "Pending Verification";

    Node *newNodePtr = new Node();
    newNodePtr->item = batch;
    newNodePtr->next = headPtr;
    headPtr = newNodePtr;
    itemCount++;

    return true;
}

//4. Edit medicine batch
bool MedicineList::editBatch(int batchID, MedicineBatch updated)
{
    if (updated.quantity <= 0 ||
        updated.medicineName.empty() ||
        updated.batchNumber.empty())
        return false;

    if (updated.expiryDate < getTodayDate())
        return false;

    Node *cur = headPtr;
    while (cur != NULL && cur->item.batchID != batchID)
        cur = cur->next;

    if (cur == NULL)
        return false;   // not found

    if (cur->item.medicineStatus == "Distributed" ||
        cur->item.medicineStatus == "Disposed")
        return false;   // no longer editable

    for (Node *temp = headPtr; temp != NULL; temp = temp->next)
    {
        if (temp != cur &&
            temp->item.medicineName == updated.medicineName &&
            temp->item.batchNumber == updated.batchNumber &&
            temp->item.expiryDate == updated.expiryDate)
            return false;
    }

    updated.batchID = batchID;
    updated.medicineStatus = "Pending Verification";
    cur->item = updated;

    return true;
}

//5. Delete medicine batch
bool MedicineList::deleteBatch(int batchID)
{
    Node *cur = headPtr;
    Node *prev = NULL;

    while (cur != NULL && cur->item.batchID != batchID)
    {
        prev = cur;
        cur = cur->next;
    }

    if (cur == NULL)
        return false;

    if (prev == NULL)
        headPtr = cur->next;
    else
        prev->next = cur->next;

    delete cur;
    itemCount--;
    return true;
}

//6. Verify medicine batch
bool MedicineList::verifyBatch(int batchID, bool approved, string remarks)
{
    for (Node *cur = headPtr; cur != NULL; cur = cur->next)
    {
        if (cur->item.batchID == batchID)
        {
            if (cur->item.medicineStatus != "Pending Verification")
                return false;
            if (approved && cur->item.expiryDate < getTodayDate())
                return false;

            if (approved)
                cur->item.medicineStatus = "Available";
            else
                cur->item.medicineStatus = "Rejected";

            cur->item.medicineRemarks = remarks;
            return true;
        }
    }
    return false;
}

// 7. Allocate medicine quantity
bool MedicineList::allocate(int batchID, int quantity)
{
    for (Node *cur = headPtr; cur != NULL; cur = cur->next)
    {
        if (cur->item.batchID == batchID)
        {
            if (quantity <= 0 || quantity > cur->item.quantity ||
                cur->item.medicineStatus != "Available" ||
                cur->item.expiryDate < getTodayDate())
                return false;

            cur->item.quantity -= quantity;

            if (cur->item.quantity == 0)
                cur->item.medicineStatus = "Distributed";
            else
                cur->item.medicineStatus = "Reserved";
            return true;
        }
    }
    return false;
}

// 8. Mark expired medicine batches
int MedicineList::markExpired(string todayDate)
{
    int count = 0;
    for (Node *cur = headPtr; cur != NULL; cur = cur->next)
    {
        string status = cur->item.medicineStatus;
        if (cur->item.expiryDate < todayDate && status != "Distributed" &&
            status != "Disposed" && status != "Expired")
        {
            cur->item.medicineStatus = "Expired";
            count++;
        }
    }
    return count;
}

// 9. Dispose medicine batch
bool MedicineList::disposeBatch(int batchID, string method)
{
    for (Node *cur = headPtr; cur != NULL; cur = cur->next)
    {
        if (cur->item.batchID == batchID)
        {
            if (method.empty() ||
                (cur->item.medicineStatus != "Expired" &&
                 cur->item.medicineStatus != "Rejected"))
                return false;

            cur->item.medicineStatus = "Disposed";
            cur->item.medicineRemarks += " | Disposal method: " + method;
            return true;
        }
    }
    return false;
}

// 10. Linear search by medicine name
MedicineBatch* MedicineList::searchByName(string keyword)
{
    if (keyword.empty())
        return NULL;

    for (Node *cur = headPtr; cur != NULL; cur = cur->next)
    {
        if (cur->item.medicineName.find(keyword) != string::npos)
            return &(cur->item);
    }
    return NULL;
}

// Split linked list into two halves
MedicineList::Node* MedicineList::split(Node *head)
{
    Node *slow = head;
    Node *fast = head->next;

    while (fast != NULL && fast->next != NULL)
    {
        slow = slow->next;
        fast = fast->next->next;
    }

    Node *second = slow->next;
    slow->next = NULL;
    return second;
}

// Merge two sorted linked lists
MedicineList::Node* MedicineList::merge(Node *left, Node *right)
{
    if (left == NULL) return right;
    if (right == NULL) return left;

    if (left->item.expiryDate <= right->item.expiryDate)
    {
        left->next = merge(left->next, right);
        return left;
    }
    right->next = merge(left, right->next);
    return right;
}

// Recursive merge sort
MedicineList::Node* MedicineList::mergeSort(Node *head)
{
    if (head == NULL || head->next == NULL)
        return head;

    Node *second = split(head);
    return merge(mergeSort(head), mergeSort(second));
}

// 11. Sort by expiry date
void MedicineList::sortByExpiry()
{
    headPtr = mergeSort(headPtr);
}

// 12. Display near-expiry medicines
void MedicineList::displayNearExpiry(int days, string todayDate)
{
    long today = dateToDays(todayDate);
    if (days <= 0 || today == -1)
    {
        cout << "Invalid number of days or date." << endl;
        return;
    }

    bool found = false;
    cout << "\n--- Near Expiry Medicines ---" << endl;

    for (Node *cur = headPtr; cur != NULL; cur = cur->next)
    {
        long expiry = dateToDays(cur->item.expiryDate);
        long left = expiry - today;

        if (cur->item.medicineStatus == "Available" &&
            expiry != -1 && left >= 0 && left <= days)
        {
            cout << "Batch ID: " << cur->item.batchID << endl
                 << "Medicine: " << cur->item.medicineName << endl
                 << "Quantity: " << cur->item.quantity << endl
                 << "Expiry Date: " << cur->item.expiryDate << endl
                 << "Days Remaining: " << left << endl
                 << "------------------------" << endl;
            found = true;
        }
    }

    if (!found)
        cout << "No near-expiry medicines found." << endl;
}

// 13. Display all medicine batches
void MedicineList::display()
{
    if (headPtr == NULL)
    {
        cout << "Medicine list is empty." << endl;
        return;
    }

    cout << "\n--- Medicine Batch List ---" << endl;

    for (Node *cur = headPtr; cur != NULL; cur = cur->next)
    {
        cout << "Batch ID: " << cur->item.batchID << endl
             << "Batch Number: " << cur->item.batchNumber << endl
             << "Medicine Name: " << cur->item.medicineName << endl
             << "Category: " << cur->item.medicineCategory << endl
             << "Quantity: " << cur->item.quantity << endl
             << "Expiry Date: " << cur->item.expiryDate << endl
             << "Donor Name: " << cur->item.donorName << endl
             << "Condition: " << cur->item.medicineCondition << endl
             << "Remarks: " << cur->item.medicineRemarks << endl
             << "Status: " << cur->item.medicineStatus << endl
             << "------------------------" << endl;
    }
}

// 14. Return number of batches
int MedicineList::getSize()
{
    return itemCount;
}

// 15. Check whether the list is empty
bool MedicineList::isEmpty()
{
    return headPtr == NULL;
}
