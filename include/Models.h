#ifndef MODELS_H
#define MODELS_H
#include <string>
using namespace std;

struct MedicineBatch
{
    int batchID, quantity;
    string batchNumber, medicineName, medicineCategory, expiryDate;
    string donorName, medicineCondition, medicineRemarks, medicineStatus;
};
#endif
