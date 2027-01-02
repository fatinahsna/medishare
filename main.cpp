#include <iostream>
#include <exception>
#include "MedicineList.h"
#include "ClinicList.h"
#include "RequestQueue.h"
#include "MedicineHashTable.h"
#include "ExpiryHeap.h"
#include "DistributionManager.h"
#include "UserAuth.h"
#include "FileManager.h"
#include "Menu.h"
using namespace std;

int main() {
    // Data structures
    MedicineList meds;
    ClinicList clinics;
    RequestQueue requests;
    MedicineHashTable hashTable(101);
    ExpiryHeap heap(1000);
    DistributionManager dm(meds, clinics, heap, hashTable);
    UserAuth auth;
    FileManager fm("data");

    // Load saved data (missing files on the first run only give warnings)
    fm.loadAll(meds, clinics, requests, auth, dm);

    // Silent default admin. Returns false if "admin" already exists in users.txt.
    bool firstRun = auth.addAccountFromFile("admin", auth.encryptPassword("admin123"), "Admin");

    Menu menu(meds, clinics, requests, hashTable, heap, dm, auth, fm);

    try {
        menu.run(firstRun);
    } catch (const exception& e) {
        cout << "\nUnexpected error: " << e.what() << endl;
    }

    fm.saveAll(meds, clinics, requests, auth, dm);
    cout << "\nData saved. Goodbye!" << endl;
    return 0;
}
