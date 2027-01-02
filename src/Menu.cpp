#include "Menu.h"
#include <iostream>
#include <iomanip>
#include <string>
#include <cstdlib>
#include <ctime>
#ifdef _WIN32
#include <windows.h>
#include <conio.h>
#endif
using namespace std;

// ======================= Colours and console helpers =======================

enum { C_DEFAULT = 7, C_GRAY = 8, C_GREEN = 10, C_CYAN = 11,
       C_RED = 12, C_MAGENTA = 13, C_YELLOW = 14 };

static void setColor(int color) {
#ifdef _WIN32
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), (WORD)color);
#else
    int ansi = 30 + ((color & 4) ? 1 : 0) + ((color & 2) ? 2 : 0) + ((color & 1) ? 4 : 0);
    cout << "\033[" << ((color & 8) ? 1 : 0) << ";" << ansi << "m";
#endif
}

static void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

static string todayDate() {
    time_t now = time(0);
    char buffer[11];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d", localtime(&now));
    return string(buffer);
}

static string centered(const string& text, int width) {
    int total = width - (int)text.length();
    if (total < 0) total = 0;
    int left = total / 2;
    return string(left, ' ') + text + string(total - left, ' ');
}

static string fit(const string& text, size_t width) {
    if (text.length() <= width) return text;
    return text.substr(0, width - 1) + ".";
}

static void showSuccess(const string& msg) {
    setColor(C_GREEN); cout << "\n [OK] " << msg << "\n"; setColor(C_DEFAULT);
}
static void showError(const string& msg) {
    setColor(C_RED); cout << "\n [X] " << msg << "\n"; setColor(C_DEFAULT);
}
static void showInfo(const string& msg) {
    setColor(C_CYAN); cout << "\n [i] " << msg << "\n"; setColor(C_DEFAULT);
}
static void showWarn(const string& msg) {
    setColor(C_YELLOW); cout << "\n [!] " << msg << "\n"; setColor(C_DEFAULT);
}

static void waitForEnter() {
    setColor(C_GRAY);
    cout << "\n Press Enter to continue...";
    setColor(C_DEFAULT);
    string dummy;
    getline(cin, dummy);
}

static void printOption(int number, const string& text, int numberColor = C_GREEN) {
    cout << "   ";
    setColor(numberColor);
    cout << "[" << number << "] ";
    setColor(C_DEFAULT);
    cout << text << "\n";
}

static void printField(const string& label, const string& value) {
    setColor(C_GRAY);
    cout << "   " << left << setw(12) << label << ": ";
    setColor(C_DEFAULT);
    cout << value << "\n";
}

static int statusColor(const string& s) {
    if (s == "Available" || s == "Approved") return C_GREEN;
    if (s == "Pending Verification" || s == "Pending") return C_YELLOW;
    if (s == "Reserved" || s == "Partially Fulfilled") return C_MAGENTA;
    if (s == "Distributed") return C_CYAN;
    if (s == "Rejected" || s == "Expired") return C_RED;
    return C_GRAY;   // Disposed and anything else
}

static void printStat(const string& label, int value) {
    setColor(value > 0 ? C_YELLOW : C_GRAY);
    cout << "  [ " << label << ": " << value << " ]";
    setColor(C_DEFAULT);
}

// ======================= Input helpers (all input is read as a line) =======================

static string cleanText(string text) {
    size_t start = 0;
    while (start < text.length() && (text[start] == ' ' || text[start] == '\t')) start++;
    size_t end = text.length();
    while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t' ||
                           text[end - 1] == '\r')) end--;
    text = text.substr(start, end - start);
    for (size_t i = 0; i < text.length(); i++)
        if (text[i] == '|') text[i] = '/';   // '|' separates fields in the data files
    return text;
}

static string readLine(const string& prompt, bool allowEmpty = false) {
    while (true) {
        setColor(C_CYAN);
        cout << " > " << prompt << ": ";
        setColor(C_DEFAULT);
        string text;
        if (!getline(cin, text)) {   // input closed
            cout << endl;
            exit(0);
        }
        text = cleanText(text);
        if (!text.empty() || allowEmpty) return text;
        showError("This field cannot be empty.");
    }
}

// Returns -1 if allowEmpty is true and the user pressed Enter
static int readInt(const string& prompt, int lo, int hi, bool allowEmpty = false) {
    while (true) {
        string text = readLine(prompt, allowEmpty);
        if (text.empty()) return -1;
        bool ok = text.length() <= 9;
        for (size_t i = 0; i < text.length() && ok; i++)
            if (text[i] < '0' || text[i] > '9') ok = false;
        if (ok) {
            int value = atoi(text.c_str());
            if (value >= lo && value <= hi) return value;
        }
        showError("Please enter a whole number from " + to_string(lo) + " to " + to_string(hi) + ".");
    }
}

static bool isValidDate(const string& d) {
    if (d.length() != 10 || d[4] != '-' || d[7] != '-') return false;
    for (int i = 0; i < 10; i++) {
        if (i == 4 || i == 7) continue;
        if (d[i] < '0' || d[i] > '9') return false;
    }
    int year = atoi(d.substr(0, 4).c_str());
    int month = atoi(d.substr(5, 2).c_str());
    int day = atoi(d.substr(8, 2).c_str());
    if (year < 2000 || month < 1 || month > 12 || day < 1) return false;

    int monthDays[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    int maxDay = monthDays[month - 1];
    if (month == 2 && leap) maxDay = 29;
    return day <= maxDay;
}

// Expiry date: a real calendar date that has not passed yet
static string readDate(const string& prompt, bool allowEmpty = false) {
    while (true) {
        string d = readLine(prompt, allowEmpty);
        if (d.empty()) return d;
        if (!isValidDate(d)) showError("Use a real date in the format YYYY-MM-DD.");
        else if (d < todayDate()) showError("That medicine has already expired.");
        else return d;
    }
}

static string readPhone(const string& prompt) {
    while (true) {
        string p = readLine(prompt);
        bool ok = p.length() >= 7 && p.length() <= 15;
        for (size_t i = 0; i < p.length() && ok; i++)
            if (!((p[i] >= '0' && p[i] <= '9') || p[i] == '-' || p[i] == '+')) ok = false;
        if (ok) return p;
        showError("Enter 7 to 15 characters: digits, '-' or '+'.");
    }
}

static bool confirm(const string& prompt) {
    while (true) {
        string answer = readLine(prompt + " (y/n)");
        if (answer == "y" || answer == "Y") return true;
        if (answer == "n" || answer == "N") return false;
        showError("Please type y or n.");
    }
}

// Password typed as stars on Windows (console only)
static string readPassword(const string& prompt) {
    setColor(C_CYAN);
    cout << " > " << prompt << ": ";
    setColor(C_DEFAULT);
#ifdef _WIN32
    string password = "";
    int ch;
    while ((ch = _getch()) != '\r' && ch != '\n') {
        if (ch == 8) {
            if (!password.empty()) { password.erase(password.length() - 1); cout << "\b \b"; }
        } else if (ch >= 32 && ch < 127) {
            password += (char)ch;
            cout << '*';
        }
    }
    cout << endl;
    return password;
#else
    string password;
    getline(cin, password);
    return password;
#endif
}

static string choose(const string& prompt, const string options[], int count) {
    for (int i = 0; i < count; i++) printOption(i + 1, options[i]);
    return options[readInt(prompt, 1, count) - 1];
}

// ======================= Display helpers =======================

static bool containsIgnoreCase(string text, string key) {
    for (size_t i = 0; i < text.length(); i++) text[i] = (char)tolower((unsigned char)text[i]);
    for (size_t i = 0; i < key.length(); i++) key[i] = (char)tolower((unsigned char)key[i]);
    return text.find(key) != string::npos;
}

// Filters used by the batch tables
//  0 all | 1 pending | 2 available/reserved | 3 donor = text | 4 expired/rejected
//  5 available/reserved, name contains text | 6 pending/rejected (editable)
//  7 editable, donor = text | 8 removable (pending/rejected/disposed)
static bool batchMatches(const MedicineBatch& b, int mode, const string& text) {
    const string& s = b.medicineStatus;
    bool live = (s == "Available" || s == "Reserved");
    bool open = (s == "Pending Verification" || s == "Rejected");
    switch (mode) {
        case 0: return true;
        case 1: return s == "Pending Verification";
        case 2: return live;
        case 3: return b.donorName == text;
        case 4: return s == "Expired" || s == "Rejected";
        case 5: return live && containsIgnoreCase(b.medicineName, text);
        case 6: return open;
        case 7: return open && b.donorName == text;
        case 8: return open || s == "Disposed";
    }
    return false;
}

static void showBatchCard(const MedicineBatch& b) {
    cout << "\n";
    setColor(C_YELLOW);
    cout << "   +-- Batch details " << string(28, '-') << "\n";
    setColor(C_DEFAULT);
    printField("Batch ID", to_string(b.batchID));
    printField("Medicine", b.medicineName);
    printField("Category", b.medicineCategory);
    printField("Batch no.", b.batchNumber);
    printField("Quantity", to_string(b.quantity));
    printField("Expiry date", b.expiryDate);
    printField("Donor", b.donorName);
    printField("Condition", b.medicineCondition);
    printField("Remarks", b.medicineRemarks);
    setColor(C_GRAY);
    cout << "   " << left << setw(12) << "Status" << ": ";
    setColor(statusColor(b.medicineStatus));
    cout << b.medicineStatus << "\n";
    setColor(C_DEFAULT);
}

static void showClinicCard(const Clinic& c) {
    cout << "\n";
    setColor(C_YELLOW);
    cout << "   +-- Clinic details " << string(27, '-') << "\n";
    setColor(C_DEFAULT);
    printField("Clinic ID", to_string(c.clinicID));
    printField("Name", c.name);
    printField("Type", c.type);
    printField("Location", c.location);
    printField("Contact", c.contactNumber);
    setColor(C_GRAY);
    cout << "   " << left << setw(12) << "Verified" << ": ";
    setColor(c.verified ? C_GREEN : C_YELLOW);
    cout << (c.verified ? "Yes" : "Not yet") << "\n";
    setColor(C_DEFAULT);
}

// ======================= Menu: construction and layout =======================

Menu::Menu(MedicineList& m, ClinicList& c, RequestQueue& r, MedicineHashTable& h,
           ExpiryHeap& e, DistributionManager& d, UserAuth& a, FileManager& f)
    : meds(m), clinics(c), requests(r), hashTable(h), heap(e), dm(d), auth(a), fm(f) {}

void Menu::header(const string& title) {
    clearScreen();
    setColor(C_CYAN);
    cout << "+" << string(62, '=') << "+\n";
    cout << "|" << centered("m e d i S h a r e", 62) << "|\n";
    cout << "|" << centered("Unused Medicine Donation & Expiry Tracking System", 62) << "|\n";
    cout << "+" << string(62, '=') << "+\n";
    setColor(C_GRAY);
    if (auth.isLoggedIn())
        cout << " User: " << auth.getCurrentUsername() << "  |  Role: "
             << auth.getCurrentRole() << "  |  Date: " << todayDate() << "\n";
    else
        cout << " Date: " << todayDate() << "\n";
    setColor(C_YELLOW);
    cout << "\n >> " << title << "\n";
    setColor(C_GRAY);
    cout << " " << string(60, '-') << "\n\n";
    setColor(C_DEFAULT);
}

// Table of batches matching a filter (see batchMatches)
void Menu::showBatches(int mode, const string& text) {
    setColor(C_CYAN);
    cout << left << setw(6) << "ID" << setw(17) << "Medicine" << setw(8) << "Batch"
         << setw(6) << "Qty" << setw(11) << "Expiry" << setw(21) << "Status"
         << setw(9) << "Donor" << "\n";
    setColor(C_GRAY);
    cout << string(78, '-') << "\n";
    setColor(C_DEFAULT);

    int shown = 0;
    for (MedicineList::Node* cur = meds.headPtr; cur != nullptr; cur = cur->next) {
        const MedicineBatch& b = cur->item;
        if (!batchMatches(b, mode, text)) continue;

        cout << left << setw(6) << b.batchID << setw(17) << fit(b.medicineName, 16)
             << setw(8) << fit(b.batchNumber, 7) << setw(6) << b.quantity
             << setw(11) << b.expiryDate;
        setColor(statusColor(b.medicineStatus));
        cout << setw(21) << b.medicineStatus;
        setColor(C_DEFAULT);
        cout << setw(9) << fit(b.donorName, 8) << "\n";
        shown++;
    }
    if (shown == 0) showInfo("No matching records.");
    else cout << "\n " << shown << " record(s)\n";
}

int Menu::countBatches(int mode, const string& text) {
    int count = 0;
    for (MedicineList::Node* cur = meds.headPtr; cur != nullptr; cur = cur->next)
        if (batchMatches(cur->item, mode, text)) count++;
    return count;
}

// Used only right after addBatch, to register the new batch in the hash table
MedicineBatch* Menu::locateBatch(int id) {
    for (MedicineList::Node* cur = meds.headPtr; cur != nullptr; cur = cur->next)
        if (cur->item.batchID == id) return &cur->item;
    return NULL;
}

int Menu::nextBatchID() {
    int id = 1001;
    while (hashTable.search(id) != NULL) id++;
    return id;
}

// ======================= Start screen, login, register =======================

void Menu::run(bool firstRun) {
    while (true) {
        header("Welcome");
        if (firstRun) {
            showInfo("First run: default admin account created  ->  admin / admin123");
            firstRun = false;
        }
        printOption(1, "Login");
        printOption(2, "Register a Donor / Clinic account");
        printOption(0, "Exit", C_RED);
        int choice = readInt("Enter choice", 0, 2);

        if (choice == 0) {
            if (confirm("Exit mediShare")) return;
        } else if (choice == 2) {
            registerScreen();
        } else {
            int result = loginScreen();
            if (result == 1) {
                string role = auth.getCurrentRole();
                if (role == "Admin") adminMenu();
                else if (role == "Donor") donorMenu();
                else clinicMenu();
                auth.logout();
                fm.saveAll(meds, clinics, requests, auth, dm);   // save on every logout
            } else if (result == -1) {
                return;
            }
        }
    }
}

int Menu::loginScreen() {
    header("Login");
    string username = readLine("Username");
    string password = readPassword("Password");

    if (auth.login(username, password)) {
        showSuccess("Welcome, " + username + "!");
        waitForEnter();
        return 1;
    }
    if (auth.isLocked()) {
        showError("Login is locked. The program will now close.");
        waitForEnter();
        return -1;
    }
    waitForEnter();
    return 0;
}

void Menu::registerScreen() {
    header("Register Account");
    string username = readLine("Choose a username");
    string password = readPassword("Choose a password (min 6 characters)");
    string again = readPassword("Confirm password");
    if (password != again) {
        showError("Passwords do not match.");
        waitForEnter();
        return;
    }
    string roles[] = {"Donor", "Clinic"};
    string role = choose("Register as", roles, 2);
    if (auth.registerUser(username, password, role))
        showSuccess("Account created. You can log in now.");
    waitForEnter();
}

// ======================= Donor =======================

void Menu::donorMenu() {
    const string me = auth.getCurrentUsername();
    while (true) {
        header("Donor Menu");
        printOption(1, "Donate medicine");
        printOption(2, "My donations (track status)");
        printOption(3, "Edit a donation awaiting verification");
        printOption(4, "Withdraw a donation");
        printOption(5, "Search available medicine");
        printOption(0, "Logout", C_RED);

        switch (readInt("Enter choice", 0, 5)) {
            case 1: donateScreen(me); break;
            case 2:
                header("My Donations");
                showBatches(3, me);
                waitForEnter();
                break;
            case 3: editBatchScreen(me); break;
            case 4: removeBatchScreen(me); break;
            case 5: searchAvailableScreen(); break;
            case 0: if (confirm("Log out")) return; break;
        }
    }
}

// fixedDonor is the donor's username, or "" when an admin adds a batch for someone
void Menu::donateScreen(const string& fixedDonor) {
    header(fixedDonor.empty() ? "Add Medicine Batch" : "Donate Medicine");

    MedicineBatch b;
    b.batchID = nextBatchID();
    b.batchNumber = readLine("Batch number (printed on the packaging)");
    b.medicineName = readLine("Medicine name");

    string categories[] = {"Antibiotic", "Pain relief", "Vitamin/Supplement", "Chronic care", "Other"};
    cout << "\n";
    b.medicineCategory = choose("Category", categories, 5);

    b.quantity = readInt("Quantity (units)", 1, 100000);
    b.expiryDate = readDate("Expiry date (YYYY-MM-DD)");
    b.donorName = fixedDonor.empty() ? readLine("Donor name") : fixedDonor;

    string conditions[] = {"Sealed", "Opened but intact"};
    cout << "\n";
    b.medicineCondition = choose("Packaging condition", conditions, 2);

    b.medicineRemarks = readLine("Remarks (Enter to skip)", true);
    b.medicineStatus = "Pending Verification";

    showBatchCard(b);
    if (!confirm("Submit this batch")) {
        showInfo("Cancelled.");
        waitForEnter();
        return;
    }

    if (meds.addBatch(b)) {
        MedicineBatch* added = locateBatch(b.batchID);
        if (added != NULL) hashTable.insert(b.batchID, added);
        showSuccess("Batch " + to_string(b.batchID) + " submitted. It will be available after verification.");
    } else {
        showError("Could not add the batch. The same medicine, batch number and expiry date may already exist.");
    }
    waitForEnter();
}

// owner = donor's username, or "" for an admin. Only Pending/Rejected batches can be edited,
// because editing resets the status and would disturb the waste statistics.
void Menu::editBatchScreen(const string& owner) {
    header("Edit Batch");
    int mode = owner.empty() ? 6 : 7;
    if (countBatches(mode, owner) == 0) {
        showInfo("Nothing to edit. Only batches awaiting verification or rejected ones can be edited.");
        waitForEnter();
        return;
    }
    showBatches(mode, owner);

    int id = readInt("Batch ID to edit (0 to cancel)", 0, 999999);
    if (id == 0) return;
    MedicineBatch* p = hashTable.search(id);
    if (p == NULL || !batchMatches(*p, mode, owner)) {
        showError("That batch cannot be edited.");
        waitForEnter();
        return;
    }

    showBatchCard(*p);
    showInfo("Press Enter to keep the current value.");
    MedicineBatch updated = *p;

    string v = readLine("Medicine name [" + p->medicineName + "]", true);
    if (!v.empty()) updated.medicineName = v;
    v = readLine("Batch number [" + p->batchNumber + "]", true);
    if (!v.empty()) updated.batchNumber = v;
    int q = readInt("Quantity [" + to_string(p->quantity) + "]", 1, 100000, true);
    if (q != -1) updated.quantity = q;
    string d = readDate("Expiry date [" + p->expiryDate + "]", true);
    if (!d.empty()) updated.expiryDate = d;
    v = readLine("Remarks [" + p->medicineRemarks + "]", true);
    if (!v.empty()) updated.medicineRemarks = v;

    if (meds.editBatch(id, updated))
        showSuccess("Batch updated. It is back to 'Pending Verification'.");
    else
        showError("Update failed. The same medicine, batch number and expiry date may already exist.");
    waitForEnter();
}

// Donors can withdraw Pending/Rejected batches. Admins can also remove Disposed records.
void Menu::removeBatchScreen(const string& owner) {
    header(owner.empty() ? "Delete Batch" : "Withdraw Donation");
    int mode = owner.empty() ? 8 : 7;
    if (countBatches(mode, owner) == 0) {
        showInfo("Nothing can be removed. Batches already available or distributed are kept for the records.");
        waitForEnter();
        return;
    }
    showBatches(mode, owner);

    int id = readInt("Batch ID to remove (0 to cancel)", 0, 999999);
    if (id == 0) return;
    MedicineBatch* p = hashTable.search(id);
    if (p == NULL || !batchMatches(*p, mode, owner)) {
        showError("That batch cannot be removed.");
        waitForEnter();
        return;
    }
    if (!confirm("Remove batch " + to_string(id) + " permanently")) return;

    if (meds.deleteBatch(id)) {
        hashTable.remove(id);    // keep the hash table in step with the list
        showSuccess("Batch removed.");
    } else {
        showError("Could not remove the batch.");
    }
    waitForEnter();
}

void Menu::searchAvailableScreen() {
    header("Search Available Medicine");
    string keyword = readLine("Medicine name (or part of it)");
    cout << "\n";
    showBatches(5, keyword);
    waitForEnter();
}

// ======================= Clinic / recipient =======================

void Menu::clinicMenu() {
    while (true) {
        header("Clinic / Recipient Menu");
        printOption(1, "Register my clinic / recipient profile");
        printOption(2, "Check my verification status");
        printOption(3, "Search available medicine");
        printOption(4, "Submit a medicine request");
        printOption(5, "Track my pending requests");
        printOption(0, "Logout", C_RED);

        switch (readInt("Enter choice", 0, 5)) {
            case 1: clinicRegisterScreen(false); break;
            case 2: clinicStatusScreen(); break;
            case 3: searchAvailableScreen(); break;
            case 4: submitRequestScreen(); break;
            case 5: trackRequestsScreen(); break;
            case 0: if (confirm("Log out")) return; break;
        }
    }
}

void Menu::clinicRegisterScreen(bool byAdmin) {
    header(byAdmin ? "Register Clinic / Recipient" : "Register Your Clinic");
    Clinic c;
    c.clinicID = 1;
    while (clinics.searchByID(c.clinicID) != NULL) c.clinicID++;

    c.name = readLine("Clinic / recipient name");
    string types[] = {"Clinic", "Individual"};
    cout << "\n";
    c.type = choose("Type", types, 2);
    c.location = readLine("Location");
    c.contactNumber = readPhone("Contact number");
    c.verified = false;

    if (!clinics.addClinic(c)) {
        showError("Could not register. Please check the details.");
        waitForEnter();
        return;
    }
    showSuccess("Registered. Clinic ID: " + to_string(c.clinicID));
    if (byAdmin) {
        if (confirm("Verify this clinic now")) {
            clinics.verifyClinic(c.clinicID);
            showSuccess("Clinic verified.");
        }
    } else {
        showInfo("Keep this ID. An admin must verify it before you can request medicine.");
    }
    waitForEnter();
}

void Menu::clinicStatusScreen() {
    header("Verification Status");
    int id = readInt("Your clinic ID", 1, 999999);
    Clinic* c = clinics.searchByID(id);
    if (c == NULL) showError("No clinic with that ID.");
    else {
        showClinicCard(*c);
        if (!c->verified) showWarn("Not verified yet. You cannot request medicine until an admin verifies you.");
    }
    waitForEnter();
}

void Menu::submitRequestScreen() {
    header("Submit Medicine Request");
    int id = readInt("Your clinic ID", 1, 999999);
    Clinic* c = clinics.searchByID(id);
    if (c == NULL) {
        showError("No clinic with that ID. Register first.");
        waitForEnter();
        return;
    }
    if (!c->verified) {
        showError("Your clinic is not verified yet, so requests are not accepted.");
        waitForEnter();
        return;
    }

    string medicine = readLine("Medicine name needed");
    int quantity = readInt("Quantity needed", 1, 100000);

    // Request ID 0 = let the queue assign the next ID
    if (requests.enqueue(Request(0, id, medicine, quantity))) {
        const RequestNode* last = requests.getFrontNode();
        while (last->next != NULL) last = last->next;
        showSuccess("Request " + to_string(last->data.requestID) + " submitted. Position in queue: "
                    + to_string(requests.getSize()));
    }
    waitForEnter();
}

void Menu::trackRequestsScreen() {
    header("My Pending Requests");
    int id = readInt("Your clinic ID", 1, 999999);
    if (clinics.searchByID(id) == NULL) {
        showError("No clinic with that ID.");
        waitForEnter();
        return;
    }

    setColor(C_CYAN);
    cout << "\n" << left << setw(8) << "Queue" << setw(10) << "Request" << setw(20) << "Medicine"
         << setw(8) << "Qty" << "Status\n";
    setColor(C_GRAY);
    cout << string(56, '-') << "\n";
    setColor(C_DEFAULT);

    int position = 0, shown = 0;
    for (const RequestNode* n = requests.getFrontNode(); n != NULL; n = n->next) {
        position++;
        if (n->data.clinicID != id) continue;
        cout << left << setw(8) << position << setw(10) << n->data.requestID
             << setw(20) << fit(n->data.medicineName, 19) << setw(8) << n->data.quantityRequested;
        setColor(statusColor(n->data.status));
        cout << n->data.status << "\n";
        setColor(C_DEFAULT);
        shown++;
    }
    if (shown == 0) showInfo("You have no pending requests. Processed requests are removed from the queue.");
    waitForEnter();
}

// ======================= Admin =======================

void Menu::adminMenu() {
    while (true) {
        header("Admin Dashboard");
        printStat("Awaiting verification", countBatches(1, ""));
        printStat("Pending requests", requests.getSize());
        cout << "\n";
        printStat("Batches", meds.getSize());
        printStat("Clinics", clinics.getSize());
        cout << "\n\n";

        printOption(1, "Manage medicine batches");
        printOption(2, "Manage clinics / recipients");
        printOption(3, "Verify donations");
        printOption(4, "Process medicine requests");
        printOption(5, "Expiry management");
        printOption(6, "Waste statistics report");
        printOption(7, "Create a staff account");
        printOption(8, "Save data now");
        printOption(0, "Logout", C_RED);

        switch (readInt("Enter choice", 0, 8)) {
            case 1: adminBatchMenu(); break;
            case 2: adminClinicMenu(); break;
            case 3: verifyDonationsScreen(); break;
            case 4: processRequestsScreen(); break;
            case 5: adminExpiryMenu(); break;
            case 6: reportScreen(); break;
            case 7: staffScreen(); break;
            case 8:
                if (fm.saveAll(meds, clinics, requests, auth, dm)) showSuccess("All data saved.");
                else showError("Some files could not be saved. Check that the data folder exists.");
                waitForEnter();
                break;
            case 0: if (confirm("Log out")) return; break;
        }
    }
}

void Menu::adminBatchMenu() {
    while (true) {
        header("Manage Medicine Batches");
        printOption(1, "View all batches");
        printOption(2, "Add a batch for a donor");
        printOption(3, "Edit a batch");
        printOption(4, "Delete a batch");
        printOption(5, "Search by medicine name");
        printOption(6, "Sort by expiry date");
        printOption(0, "Back", C_RED);

        switch (readInt("Enter choice", 0, 6)) {
            case 1:
                header("All Batches");
                showBatches(0, "");
                waitForEnter();
                break;
            case 2: donateScreen(""); break;
            case 3: editBatchScreen(""); break;
            case 4: removeBatchScreen(""); break;
            case 5: {
                header("Search Batch");
                string keyword = readLine("Medicine name (exact capitalisation)");
                MedicineBatch* found = meds.searchByName(keyword);
                if (found == NULL) showInfo("No batch found with that name.");
                else showBatchCard(*found);
                waitForEnter();
                break;
            }
            case 6:
                meds.sortByExpiry();
                header("Batches Sorted by Expiry Date");
                showBatches(0, "");
                waitForEnter();
                break;
            case 0: return;
        }
    }
}

void Menu::adminClinicMenu() {
    while (true) {
        header("Manage Clinics / Recipients");
        printOption(1, "View all clinics");
        printOption(2, "Register a clinic");
        printOption(3, "Edit a clinic");
        printOption(4, "Delete a clinic");
        printOption(5, "Search by name");
        printOption(6, "Sort by name");
        printOption(7, "Verify a clinic");
        printOption(0, "Back", C_RED);

        switch (readInt("Enter choice", 0, 7)) {
            case 1:
                header("All Clinics");
                clinics.display();
                waitForEnter();
                break;
            case 2: clinicRegisterScreen(true); break;
            case 3: clinicEditScreen(); break;
            case 4: {
                header("Delete Clinic");
                clinics.display();
                int id = readInt("\n Clinic ID to delete (0 to cancel)", 0, 999999);
                if (id != 0 && confirm("Delete clinic " + to_string(id))) {
                    if (clinics.deleteClinic(id)) showSuccess("Clinic deleted.");
                    else showError("No clinic with that ID.");
                    waitForEnter();
                }
                break;
            }
            case 5: {
                header("Search Clinic");
                string keyword = readLine("Clinic name (or part of it)");
                Clinic* c = clinics.searchByName(keyword);
                if (c == NULL) showInfo("No clinic found.");
                else showClinicCard(*c);
                waitForEnter();
                break;
            }
            case 6:
                clinics.sortByName();
                header("Clinics Sorted by Name");
                clinics.display();
                waitForEnter();
                break;
            case 7: {
                header("Verify Clinic");
                clinics.display();
                int id = readInt("\n Clinic ID to verify (0 to cancel)", 0, 999999);
                if (id != 0) {
                    if (clinics.verifyClinic(id)) showSuccess("Clinic verified.");
                    else showError("No such clinic, or it is already verified.");
                    waitForEnter();
                }
                break;
            }
            case 0: return;
        }
    }
}

void Menu::clinicEditScreen() {
    header("Edit Clinic");
    clinics.display();
    int id = readInt("\n Clinic ID to edit (0 to cancel)", 0, 999999);
    if (id == 0) return;
    Clinic* c = clinics.searchByID(id);
    if (c == NULL) {
        showError("No clinic with that ID.");
        waitForEnter();
        return;
    }

    showClinicCard(*c);
    showInfo("Press Enter to keep the current value.");
    Clinic updated = *c;
    string v = readLine("Name [" + c->name + "]", true);
    if (!v.empty()) updated.name = v;
    v = readLine("Location [" + c->location + "]", true);
    if (!v.empty()) updated.location = v;
    v = readLine("Contact number [" + c->contactNumber + "]", true);
    if (!v.empty()) updated.contactNumber = v;

    if (clinics.editClinic(id, updated)) showSuccess("Clinic updated.");
    else showError("Update failed. Please check the details.");
    waitForEnter();
}

void Menu::verifyDonationsScreen() {
    header("Verify Donations");
    if (countBatches(1, "") == 0) {
        showInfo("No donations are waiting for verification.");
        waitForEnter();
        return;
    }
    showBatches(1, "");

    int id = readInt("Batch ID to verify (0 to go back)", 0, 999999);
    if (id == 0) return;
    MedicineBatch* p = hashTable.search(id);
    if (p == NULL || p->medicineStatus != "Pending Verification") {
        showError("That batch is not waiting for verification.");
        waitForEnter();
        return;
    }

    showBatchCard(*p);
    cout << "\n";
    printOption(1, "Approve (safe to distribute)");
    printOption(2, "Reject (damaged / unsuitable)", C_RED);
    printOption(0, "Skip", C_GRAY);
    int decision = readInt("Decision", 0, 2);
    if (decision == 0) return;

    if (decision == 1) {
        string remarks = readLine("Verification remarks (Enter to skip)", true);
        int quantity = p->quantity;
        if (meds.verifyBatch(id, true, remarks)) {
            if (!heap.insert(*p))
                showWarn("The expiry heap is full, so this batch cannot be matched automatically.");
            dm.recordDonation(quantity);      // counted as donated only once verified
            showSuccess("Batch approved and added to the expiry-priority queue.");
        } else {
            showError("Could not approve. The batch may have expired.");
        }
    } else {
        string reason = readLine("Reason for rejection");
        if (meds.verifyBatch(id, false, reason)) showSuccess("Batch rejected.");
        else showError("Could not reject the batch.");
    }
    waitForEnter();
}

void Menu::processRequestsScreen() {
    header("Process Medicine Requests");
    if (requests.isEmpty()) {
        showInfo("There are no pending requests.");
        waitForEnter();
        return;
    }
    requests.display();
    cout << "\n";
    if (!confirm("Match all requests now, earliest expiry first")) return;

    cout << "\n";
    setColor(C_CYAN);
    cout << left << setw(8) << "Request" << setw(8) << "Clinic" << setw(18) << "Medicine"
         << setw(7) << "Asked" << setw(7) << "Given" << "Result\n";
    setColor(C_GRAY);
    cout << string(66, '-') << "\n";
    setColor(C_DEFAULT);

    int handled = 0, satisfied = 0;
    while (!requests.isEmpty()) {
        Request r = requests.dequeue();             // first come, first served
        bool any = dm.matchRequest(r);              // nearest-expiry batches are allocated first
        handled++;
        if (any) satisfied++;

        cout << left << setw(8) << r.requestID << setw(8) << r.clinicID
             << setw(18) << fit(r.medicineName, 17) << setw(7) << r.quantityRequested
             << setw(7) << r.quantityFulfilled;
        setColor(statusColor(r.status));
        cout << r.status << "\n";
        setColor(C_DEFAULT);
    }
    cout << "\n " << satisfied << " of " << handled << " request(s) at least partly fulfilled.\n";
    showInfo("Processed requests leave the queue. A clinic can submit a new request for anything unfulfilled.");
    waitForEnter();
}

void Menu::adminExpiryMenu() {
    while (true) {
        header("Expiry Management");
        printOption(1, "Near-expiry alerts");
        printOption(2, "Mark expired batches");
        printOption(3, "Dispose of expired / rejected batches");
        printOption(0, "Back", C_RED);

        switch (readInt("Enter choice", 0, 3)) {
            case 1: nearExpiryScreen(); break;
            case 2: markExpiredScreen(); break;
            case 3: disposeScreen(); break;
            case 0: return;
        }
    }
}

void Menu::nearExpiryScreen() {
    header("Near-Expiry Alerts");
    int days = readInt("Show batches expiring within how many days", 1, 3650);
    meds.displayNearExpiry(days, todayDate());
    waitForEnter();
}

void Menu::markExpiredScreen() {
    header("Mark Expired Batches");
    string today = todayDate();

    // Units that were counted as donated and are about to expire
    int units = 0;
    for (MedicineList::Node* cur = meds.headPtr; cur != nullptr; cur = cur->next) {
        const MedicineBatch& b = cur->item;
        if ((b.medicineStatus == "Available" || b.medicineStatus == "Reserved") && b.expiryDate < today)
            units += b.quantity;
    }

    int count = meds.markExpired(today);
    dm.recordExpiry(units);

    if (count == 0) showSuccess("No batches have expired today.");
    else showWarn(to_string(count) + " batch(es) marked as Expired (" + to_string(units) +
                  " units were still unused).");
    waitForEnter();
}

void Menu::disposeScreen() {
    header("Dispose of Medicine");
    if (countBatches(4, "") == 0) {
        showInfo("No expired or rejected batches to dispose of.");
        waitForEnter();
        return;
    }
    showBatches(4, "");

    int id = readInt("Batch ID to dispose (0 to cancel)", 0, 999999);
    if (id == 0) return;
    MedicineBatch* p = hashTable.search(id);
    if (p == NULL || (p->medicineStatus != "Expired" && p->medicineStatus != "Rejected")) {
        showError("That batch cannot be disposed of.");
        waitForEnter();
        return;
    }

    string methods[] = {"Returned to pharmacy", "Hospital incineration", "Authorised disposal site"};
    cout << "\n";
    string method = choose("Disposal method", methods, 3);

    bool wasExpired = (p->medicineStatus == "Expired");
    int quantity = p->quantity;
    if (meds.disposeBatch(id, method)) {
        if (wasExpired) dm.recordDisposal(quantity);   // rejected batches were never counted as donated
        showSuccess("Disposal recorded.");
    } else {
        showError("Could not record the disposal.");
    }
    waitForEnter();
}

void Menu::reportScreen() {
    header("Waste Statistics Report");
    dm.display();

    double rate = dm.getWasteReductionRate();
    int filled = (int)(rate / 5.0);
    if (filled < 0) filled = 0;
    if (filled > 20) filled = 20;

    cout << "\n Waste reduction  [";
    setColor(C_GREEN);
    cout << string(filled, '#');
    setColor(C_GRAY);
    cout << string(20 - filled, '-');
    setColor(C_DEFAULT);
    cout << "] " << fixed << setprecision(1) << rate << "%\n";
    showInfo("Higher is better: the share of donated medicine that reached recipients.");
    waitForEnter();
}

void Menu::staffScreen() {
    header("Create Account");
    string username = readLine("Username");
    string password = readPassword("Password (min 6 characters)");
    string roles[] = {"Admin", "Donor", "Clinic"};
    cout << "\n";
    string role = choose("Role", roles, 3);
    if (auth.registerUser(username, password, role))
        showSuccess("Account created.");
    waitForEnter();
}
