#ifndef MODELS_H
#define MODELS_H
#include <string>
using namespace std;

struct MedicineBatch
{
    int batchID, quantity;
    string batchNumber, name, category, expiryDate;
    string donorName, condition, remarks, status;
};

#endif
