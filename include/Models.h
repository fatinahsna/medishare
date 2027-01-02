#ifndef MODELS_H
#define MODELS_H
#include <string>
using namespace std;


struct Clinic {
    int clinicID = 0;
    string name;
    string type;            // "Clinic" or "Individual"
    string location;
    string contactNumber;
    bool verified = false;
};

struct MedicineBatch
{
    int batchID, quantity;
    string batchNumber, medicineName, medicineCategory, expiryDate;
    string donorName, medicineCondition, medicineRemarks, medicineStatus;
};
#endif
