#ifndef FILEMANAGER_H
#define FILEMANAGER_H

#include <string>
#include "MedicineList.h"
#include "ClinicList.h"
#include "RequestQueue.h"
#include "UserAuth.h"
#include "DistributionManager.h"

class FileManager {
private:
    std::string folderPath;

    std::string buildPath(const std::string& fileName) const;
    bool fileExists(const std::string& fileName) const;

    // Save: ADT -> text (one record per line, fields separated by '|')
    std::string medicinesToText(MedicineList& meds);
    std::string clinicsToText(ClinicList& clinics);
    std::string requestsToText(RequestQueue& queue);
    std::string usersToText(UserAuth& auth);
    std::string reportToText(DistributionManager& dm);

    // Load: text -> ADT (invalid lines are skipped with a warning)
    bool medicinesFromText(const std::string& data, MedicineList& meds);
    bool clinicsFromText(const std::string& data, ClinicList& clinics);
    bool requestsFromText(const std::string& data, RequestQueue& queue);
    bool usersFromText(const std::string& data, UserAuth& auth);
    bool reportFromText(const std::string& data, DistributionManager& dm);

    // Refills the hash table and the expiry heap from the loaded medicine list
    void rebuildIndexes(MedicineList& meds, DistributionManager& dm);

public:
    FileManager(std::string folderPath);
    ~FileManager();

    bool writeFile(std::string fileName, std::string content);
    std::string readFile(std::string fileName);

    bool saveAll(MedicineList& meds, ClinicList& clinics, RequestQueue& queue,
                 UserAuth& auth, DistributionManager& dm);
    bool loadAll(MedicineList& meds, ClinicList& clinics, RequestQueue& queue,
                 UserAuth& auth, DistributionManager& dm);
};

#endif
