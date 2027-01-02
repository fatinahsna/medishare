#ifndef MENU_H
#define MENU_H

#include <string>
#include "MedicineList.h"
#include "ClinicList.h"
#include "RequestQueue.h"
#include "MedicineHashTable.h"
#include "ExpiryHeap.h"
#include "DistributionManager.h"
#include "UserAuth.h"
#include "FileManager.h"

// User interface only: it holds no data of its own and calls the ADTs.
class Menu {
private:
    MedicineList& meds;
    ClinicList& clinics;
    RequestQueue& requests;
    MedicineHashTable& hashTable;
    ExpiryHeap& heap;
    DistributionManager& dm;
    UserAuth& auth;
    FileManager& fm;

    // Layout and navigation
    void header(const std::string& title);
    int loginScreen();                 // 1 = logged in, 0 = failed, -1 = locked
    void registerScreen();
    void donorMenu();
    void clinicMenu();
    void adminMenu();
    void adminBatchMenu();
    void adminClinicMenu();
    void adminExpiryMenu();

    // Medicine screens
    void donateScreen(const std::string& fixedDonor);
    void editBatchScreen(const std::string& owner);
    void removeBatchScreen(const std::string& owner);
    void searchAvailableScreen();
    void verifyDonationsScreen();
    void nearExpiryScreen();
    void markExpiredScreen();
    void disposeScreen();

    // Clinic and request screens
    void clinicRegisterScreen(bool byAdmin);
    void clinicEditScreen();
    void clinicStatusScreen();
    void submitRequestScreen();
    void trackRequestsScreen();
    void processRequestsScreen();

    // Reports and accounts
    void reportScreen();
    void staffScreen();

    // Helpers
    void showBatches(int mode, const std::string& text);
    int countBatches(int mode, const std::string& text);
    MedicineBatch* locateBatch(int id);
    int nextBatchID();

public:
    Menu(MedicineList& meds, ClinicList& clinics, RequestQueue& requests,
         MedicineHashTable& hashTable, ExpiryHeap& heap, DistributionManager& dm,
         UserAuth& auth, FileManager& fm);

    void run(bool firstRun);
};

#endif
