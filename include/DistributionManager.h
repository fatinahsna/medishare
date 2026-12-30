#ifndef DISTRIBUTIONMANAGER_H
#define DISTRIBUTIONMANAGER_H
#include "Models.h"
#include "MedicineList.h"
#include "ClinicList.h"
#include "ExpiryHeap.h"
#include "RequestQueue.h"

class DistributionManager
{
private:
    MedicineList &meds;
    ClinicList &clinics;
    ExpiryHeap &heap;

    int totalDonated;
    int totalDistributed;
    int totalExpired;
    int totalDisposed;
    int totalRemaining;

public:
    DistributionManager(MedicineList &meds,
                        ClinicList &clinics,
                        ExpiryHeap &heap);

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
