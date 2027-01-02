#ifndef DISTRIBUTIONMANAGER_H
#define DISTRIBUTIONMANAGER_H
#include "Models.h"
#include "MedicineList.h"
#include "ClinicList.h"
#include "ExpiryHeap.h"
#include "RequestQueue.h"
#include "MedicineHashTable.h"


class DistributionManager
{
private:
    MedicineList &meds;
    ClinicList &clinics;
    ExpiryHeap &heap;
    MedicineHashTable &hashTable;

    int totalDonated;
    int totalDistributed;
    int totalExpired;
    int totalDisposed;
    int totalRemaining;

    friend class FileManager;

public:
    DistributionManager(MedicineList &meds,
                        ClinicList &clinics,
                        ExpiryHeap &heap,
                        MedicineHashTable &hashTable);

    ~DistributionManager();

    bool matchRequest(Request &request);
    int processAllRequests(RequestQueue &queue);

    void recordDonation(int quantity);
    void recordExpiry(int quantity);
    void recordDisposal(int quantity);

    double getWasteReductionRate();
    void display();
};

#endif
