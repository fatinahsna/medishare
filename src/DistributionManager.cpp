#include "DistributionManager.h"
#include <iostream>
#include <iomanip>
#include <ctime>
using namespace std;

// Get today's date
static string getTodayDate()
{
    time_t ct = time(0);
    char buffer[11];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d", localtime(&ct));
    return buffer;
}

// 1. Constructor
DistributionManager::DistributionManager(MedicineList &meds,
                                         ClinicList &clinics,
                                         ExpiryHeap &heap,
                                         MedicineHashTable &hashTable)
    : meds(meds), clinics(clinics), heap(heap), hashTable(hashTable)
{
    totalDonated = totalDistributed = totalExpired = 0;
    totalDisposed = totalRemaining = 0;
}

// 2. Destructor
DistributionManager::~DistributionManager()
{
}

// 3. Match medicine request
bool DistributionManager::matchRequest(Request &request)
{
    request.quantityFulfilled = 0;
    request.status = "Rejected";

    Clinic *clinic = clinics.searchByID(request.clinicID);
    if (clinic == NULL || !clinic->verified || request.quantityRequested <= 0)
        return false;

    int remaining = request.quantityRequested;
    string today = getTodayDate();

    MedicineBatch *temp = new MedicineBatch[heap.getSize()];
    int count = 0;

    while (!heap.isEmpty() && remaining > 0)
    {
        int id = heap.extractMin().batchID;
        MedicineBatch *current = hashTable.search(id);

        if (current == NULL || current->medicineStatus != "Available" ||
            current->expiryDate < today)
            continue;

        if (current->medicineName == request.medicineName)
        {
            int quantity = remaining;
            if (current->quantity < quantity)
                quantity = current->quantity;

            if (quantity <= totalRemaining && meds.allocate(id, quantity))
            {
                remaining -= quantity;
                totalDistributed += quantity;
                totalRemaining -= quantity;
            }
        }

        if (current->medicineStatus == "Available")
            temp[count++] = *current;
    }

    for (int i = 0; i < count; i++)
        heap.insert(temp[i]);
    delete[] temp;

    request.quantityFulfilled = request.quantityRequested - remaining;

    if (remaining == 0)
        request.status = "Approved";
    else if (request.quantityFulfilled > 0)
        request.status = "Partially Fulfilled";

    return request.quantityFulfilled > 0;
}

// 4. Process all pending requests
int DistributionManager::processAllRequests(RequestQueue &queue)
{
    int count = 0;
    while (!queue.isEmpty())
    {
        Request request = queue.dequeue();
        if (matchRequest(request))
            count++;
    }
    return count;
}

// 5. Record donation
void DistributionManager::recordDonation(int quantity)
{
    if (quantity > 0)
    {
        totalDonated += quantity;
        totalRemaining += quantity;
    }
}

// 6. Record expired medicine
void DistributionManager::recordExpiry(int quantity)
{
    if (quantity > 0 && quantity <= totalRemaining)
    {
        totalExpired += quantity;
        totalRemaining -= quantity;
    }
}

// 7. Record disposal
void DistributionManager::recordDisposal(int quantity)
{
    if (quantity > 0 && quantity <= totalExpired - totalDisposed)
        totalDisposed += quantity;
}

// 8. Waste reduction rate
double DistributionManager::getWasteReductionRate()
{
    if (totalDonated == 0)
        return 0;
    return 100.0 * totalDistributed / totalDonated;
}

// 9. Display report
void DistributionManager::display()
{
    cout << "\n--- Waste Statistics Report ---\n"
         << "Total Donated: " << totalDonated << endl
         << "Total Distributed: " << totalDistributed << endl
         << "Total Expired: " << totalExpired << endl
         << "Total Disposed: " << totalDisposed << endl
         << "Total Remaining: " << totalRemaining << endl
         << "Waste Reduction Rate: " << fixed << setprecision(2)
         << getWasteReductionRate() << "%" << endl
         << "------------------------------" << endl;
}
