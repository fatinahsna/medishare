#include "FileManager.h"
#include <iostream>
#include <fstream>
#include <sstream>
using namespace std;

// ---------- Helpers (only used in this file) ----------

static string intToText(int value) {
    ostringstream oss;
    oss << value;
    return oss.str();
}

// '|' separates fields, so a '|' or line break typed by a user would corrupt the file.
// (disposeBatch also puts a '|' inside the remarks.) Replace them before saving.
static string cleanField(string text) {
    for (size_t i = 0; i < text.length(); i++) {
        if (text[i] == '|')
            text[i] = '/';
        else if (text[i] == '\n' || text[i] == '\r')
            text[i] = ' ';
    }
    return text;
}

// Accepts whole numbers 0 to 999999999 only
static bool parseInt(const string& text, int& result) {
    size_t len = text.length();
    if (len == 0 || len > 9) return false;
    int value = 0;
    for (size_t i = 0; i < len; i++) {
        if (text[i] < '0' || text[i] > '9') return false;
        value = value * 10 + (text[i] - '0');
    }
    result = value;
    return true;
}

// Reads the next line of data starting at pos. Returns false at the end.
static bool nextLine(const string& data, size_t& pos, string& line) {
    if (pos >= data.length()) return false;
    size_t end = data.find('\n', pos);
    if (end == string::npos) end = data.length();
    line = data.substr(pos, end - pos);
    pos = end + 1;
    if (!line.empty() && line[line.length() - 1] == '\r')
        line.erase(line.length() - 1);   // Windows line ending
    return true;
}

// Splits a line at '|'. Returns how many fields were found (empty fields count).
static int splitLine(const string& line, string fields[], int maxFields) {
    int count = 0;
    string current = "";
    for (size_t i = 0; i <= line.length(); i++) {
        if (i == line.length() || line[i] == '|') {
            if (count < maxFields) fields[count] = current;
            count++;
            current = "";
        } else {
            current += line[i];
        }
    }
    return count;
}

// ---------- Constructor, destructor, basic file operations ----------

FileManager::FileManager(string path) {
    if (path.empty()) path = "data";
    folderPath = path;
}

FileManager::~FileManager() {
    // Every file is opened and closed inside its own function
}

string FileManager::buildPath(const string& fileName) const {
    char last = folderPath[folderPath.length() - 1];
    if (last == '/' || last == '\\') return folderPath + fileName;
    return folderPath + "/" + fileName;
}

bool FileManager::fileExists(const string& fileName) const {
    ifstream in(buildPath(fileName).c_str());
    return in.is_open();
}

bool FileManager::writeFile(string fileName, string content) {
    ofstream out(buildPath(fileName).c_str());
    if (!out.is_open()) return false;
    out << content;
    bool ok = out.good();
    out.close();
    return ok;
}

string FileManager::readFile(string fileName) {
    ifstream in(buildPath(fileName).c_str());
    if (!in.is_open()) return "";
    string content = "";
    string line;
    while (getline(in, line))
        content += line + "\n";
    in.close();
    return content;
}

// ---------- Save: ADT -> text ----------

// batchID|batchNumber|name|category|quantity|expiry|donor|condition|remarks|status
string FileManager::medicinesToText(MedicineList& meds) {
    string out = "";
    for (MedicineList::Node* cur = meds.headPtr; cur != nullptr; cur = cur->next) {
        const MedicineBatch& b = cur->item;
        out += intToText(b.batchID) + "|" + cleanField(b.batchNumber) + "|" +
               cleanField(b.medicineName) + "|" + cleanField(b.medicineCategory) + "|" +
               intToText(b.quantity) + "|" + cleanField(b.expiryDate) + "|" +
               cleanField(b.donorName) + "|" + cleanField(b.medicineCondition) + "|" +
               cleanField(b.medicineRemarks) + "|" + cleanField(b.medicineStatus) + "\n";
    }
    return out;
}

// clinicID|name|type|location|contact|verified (1 or 0)
string FileManager::clinicsToText(ClinicList& clinics) {
    string out = "";
    for (ClinicList::Node* cur = clinics.head; cur != nullptr; cur = cur->next) {
        const Clinic& c = cur->data;
        out += intToText(c.clinicID) + "|" + cleanField(c.name) + "|" +
               cleanField(c.type) + "|" + cleanField(c.location) + "|" +
               cleanField(c.contactNumber) + "|" + (c.verified ? "1" : "0") + "\n";
    }
    return out;
}

// requestID|clinicID|medicineName|quantityRequested|quantityFulfilled|status (front to rear)
string FileManager::requestsToText(RequestQueue& queue) {
    string out = "";
    for (const RequestNode* cur = queue.getFrontNode(); cur != nullptr; cur = cur->next) {
        const Request& r = cur->data;
        out += intToText(r.requestID) + "|" + intToText(r.clinicID) + "|" +
               cleanField(r.medicineName) + "|" + intToText(r.quantityRequested) + "|" +
               intToText(r.quantityFulfilled) + "|" + cleanField(r.status) + "\n";
    }
    return out;
}

// username|encryptedPassword|role (passwords are already encrypted hex text)
string FileManager::usersToText(UserAuth& auth) {
    string out = "";
    for (const Account* cur = auth.getHead(); cur != nullptr; cur = cur->next) {
        out += cur->username + "|" + cur->encryptedPassword + "|" + cur->role + "\n";
    }
    return out;
}

// donated|distributed|expired|disposed|remaining
string FileManager::reportToText(DistributionManager& dm) {
    return intToText(dm.totalDonated) + "|" + intToText(dm.totalDistributed) + "|" +
           intToText(dm.totalExpired) + "|" + intToText(dm.totalDisposed) + "|" +
           intToText(dm.totalRemaining) + "\n";
}

// ---------- Load: text -> ADT ----------

// Loads straight into the list (not through addBatch), because addBatch would reset
// every status to Pending Verification and reject batches that have since expired.
bool FileManager::medicinesFromText(const string& data, MedicineList& meds) {
    MedicineList::Node* tail = meds.headPtr;
    while (tail != nullptr && tail->next != nullptr)
        tail = tail->next;

    size_t pos = 0;
    string line;
    while (nextLine(data, pos, line)) {
        if (line.empty()) continue;

        string f[10];
        int id, qty;
        bool valid = (splitLine(line, f, 10) == 10) &&
                     parseInt(f[0], id) && parseInt(f[4], qty) &&
                     id > 0 && !f[2].empty() && !f[5].empty() && !f[9].empty();

        if (valid) {
            for (MedicineList::Node* cur = meds.headPtr; cur != nullptr; cur = cur->next) {
                if (cur->item.batchID == id) { valid = false; break; }   // duplicate ID
            }
        }
        if (!valid) {
            cout << "Warning: skipped invalid medicine line: " << line << endl;
            continue;
        }

        MedicineList::Node* node = new MedicineList::Node();
        node->item.batchID = id;
        node->item.batchNumber = f[1];
        node->item.medicineName = f[2];
        node->item.medicineCategory = f[3];
        node->item.quantity = qty;
        node->item.expiryDate = f[5];
        node->item.donorName = f[6];
        node->item.medicineCondition = f[7];
        node->item.medicineRemarks = f[8];
        node->item.medicineStatus = f[9];
        node->next = nullptr;

        if (tail == nullptr) meds.headPtr = node;   // first node
        else tail->next = node;
        tail = node;
        meds.itemCount++;
    }
    return true;
}

// Uses addClinic (it appends at the tail and validates), then restores the verified flag
bool FileManager::clinicsFromText(const string& data, ClinicList& clinics) {
    size_t pos = 0;
    string line;
    while (nextLine(data, pos, line)) {
        if (line.empty()) continue;

        string f[6];
        int id;
        if (splitLine(line, f, 6) != 6 || !parseInt(f[0], id) ||
            (f[5] != "0" && f[5] != "1")) {
            cout << "Warning: skipped invalid clinic line: " << line << endl;
            continue;
        }

        Clinic c;
        c.clinicID = id;
        c.name = f[1];
        c.type = f[2];
        c.location = f[3];
        c.contactNumber = f[4];
        c.verified = false;

        if (!clinics.addClinic(c)) {
            cout << "Warning: skipped invalid clinic line: " << line << endl;
            continue;
        }
        if (f[5] == "1")
            clinics.verifyClinic(id);
    }
    return true;
}

// Requests are enqueued in file order, so the first-come first-served order is kept
bool FileManager::requestsFromText(const string& data, RequestQueue& queue) {
    size_t pos = 0;
    string line;
    while (nextLine(data, pos, line)) {
        if (line.empty()) continue;

        string f[6];
        int reqID, clinicID, qty;
        if (splitLine(line, f, 6) != 6 || !parseInt(f[0], reqID) ||
            !parseInt(f[1], clinicID) || !parseInt(f[3], qty)) {
            cout << "Warning: skipped invalid request line: " << line << endl;
            continue;
        }
        if (!queue.enqueue(Request(reqID, clinicID, f[2], qty)))
            cout << "Warning: request rejected while loading: " << line << endl;
    }
    return true;
}

bool FileManager::usersFromText(const string& data, UserAuth& auth) {
    size_t pos = 0;
    string line;
    while (nextLine(data, pos, line)) {
        if (line.empty()) continue;

        string f[3];
        if (splitLine(line, f, 3) != 3 || !auth.addAccountFromFile(f[0], f[1], f[2]))
            cout << "Warning: skipped invalid user line." << endl;   // never print the line itself
    }
    return true;
}

// One line with five counters. If the file is invalid, the counters stay unchanged.
bool FileManager::reportFromText(const string& data, DistributionManager& dm) {
    size_t pos = 0;
    string line;
    while (nextLine(data, pos, line)) {
        if (line.empty()) continue;

        string f[5];
        int v[5];
        if (splitLine(line, f, 5) != 5) return false;
        for (int i = 0; i < 5; i++) {
            if (!parseInt(f[i], v[i])) return false;
        }
        dm.totalDonated = v[0];
        dm.totalDistributed = v[1];
        dm.totalExpired = v[2];
        dm.totalDisposed = v[3];
        dm.totalRemaining = v[4];
        return true;
    }
    return true;   // empty file: keep the zero counters
}

// The hash table and heap are not saved, so they are rebuilt from the list after loading
void FileManager::rebuildIndexes(MedicineList& meds, DistributionManager& dm) {
    for (MedicineList::Node* cur = meds.headPtr; cur != nullptr; cur = cur->next) {
        dm.hashTable.insert(cur->item.batchID, &cur->item);

        if (cur->item.medicineStatus == "Available") {
            if (!dm.heap.insert(cur->item))
                cout << "Warning: expiry heap is full. Batch " << cur->item.batchID
                     << " was not added." << endl;
        }
    }
}

// ---------- Save all / load all ----------

bool FileManager::saveAll(MedicineList& meds, ClinicList& clinics, RequestQueue& queue,
                          UserAuth& auth, DistributionManager& dm) {
    bool ok = true;

    if (!writeFile("medicines.txt", medicinesToText(meds))) {
        cout << "Error: could not save medicines.txt" << endl;
        ok = false;
    }
    if (!writeFile("clinics.txt", clinicsToText(clinics))) {
        cout << "Error: could not save clinics.txt" << endl;
        ok = false;
    }
    if (!writeFile("requests.txt", requestsToText(queue))) {
        cout << "Error: could not save requests.txt" << endl;
        ok = false;
    }
    if (!writeFile("users.txt", usersToText(auth))) {
        cout << "Error: could not save users.txt" << endl;
        ok = false;
    }
    if (!writeFile("report.txt", reportToText(dm))) {
        cout << "Error: could not save report.txt" << endl;
        ok = false;
    }
    return ok;
}

// Call once at start-up, on empty ADTs. A missing file is a warning, not a crash.
bool FileManager::loadAll(MedicineList& meds, ClinicList& clinics, RequestQueue& queue,
                          UserAuth& auth, DistributionManager& dm) {
    bool ok = true;

    if (fileExists("users.txt")) usersFromText(readFile("users.txt"), auth);
    else { cout << "Warning: users.txt not found." << endl; ok = false; }

    if (fileExists("clinics.txt")) clinicsFromText(readFile("clinics.txt"), clinics);
    else { cout << "Warning: clinics.txt not found." << endl; ok = false; }

    if (fileExists("medicines.txt")) medicinesFromText(readFile("medicines.txt"), meds);
    else { cout << "Warning: medicines.txt not found." << endl; ok = false; }

    if (fileExists("requests.txt")) requestsFromText(readFile("requests.txt"), queue);
    else { cout << "Warning: requests.txt not found." << endl; ok = false; }

    if (fileExists("report.txt")) {
        if (!reportFromText(readFile("report.txt"), dm)) {
            cout << "Warning: report.txt is invalid. Counters start at 0." << endl;
            ok = false;
        }
    } else {
        cout << "Warning: report.txt not found." << endl;
        ok = false;
    }

    rebuildIndexes(meds, dm);
    return ok;
}
