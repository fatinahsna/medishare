#include "UserAuth.h"
#include <iostream>
using namespace std;

UserAuth::UserAuth() : head(nullptr), currentUser(nullptr), failedAttempts(0) {}

UserAuth::~UserAuth() {
    while (head != nullptr) {
        Account* temp = head;
        head = head->next;
        delete temp;
    }
    currentUser = nullptr;
}

// Linear search through the linked list
Account* UserAuth::findAccount(const string& username) const {
    for (Account* cur = head; cur != nullptr; cur = cur->next)
        if (cur->username == username) return cur;
    return nullptr;
}

bool UserAuth::isValidRole(const string& role) const {
    return role == "Admin" || role == "Donor" || role == "Clinic";
}

bool UserAuth::registerUser(string username, string password, string role) {
    if (username.empty()) {
        cout << "Error: Username cannot be empty.\n";
        return false;
    }
    if (username.find('|') != string::npos || username.find(' ') != string::npos) {
        cout << "Error: Username cannot contain spaces or '|'.\n";
        return false;
    }
    if (findAccount(username) != nullptr) {
        cout << "Error: Username already exists.\n";
        return false;
    }
    if (password.length() < 6) {
        cout << "Error: Password must be at least 6 characters.\n";
        return false;
    }
    if (!isValidRole(role)) {
        cout << "Error: Role must be Admin, Donor or Clinic.\n";
        return false;
    }
    Account* acc = new Account(username, encryptPassword(password), role);
    acc->next = head;          // insert at head: O(1)
    head = acc;
    return true;
}

bool UserAuth::login(string username, string password) {
    if (isLoggedIn()) {
        cout << "Error: " << currentUser->username << " is already logged in. Log out first.\n";
        return false;
    }
    if (isLocked()) {
        cout << "Error: Too many failed attempts. Login is locked.\n";
        return false;
    }
    Account* acc = findAccount(username);
    if (acc != nullptr && acc->encryptedPassword == encryptPassword(password)) {
        currentUser = acc;
        failedAttempts = 0;
        return true;
    }
    failedAttempts++;
    if (isLocked())
        cout << "Invalid username or password. Login locked after " << MAX_ATTEMPTS << " failed tries.\n";
    else
        cout << "Invalid username or password. Attempts left: " << (MAX_ATTEMPTS - failedAttempts) << "\n";
    return false;
}

void UserAuth::logout() {
    currentUser = nullptr;
    failedAttempts = 0;
}

// Manually coded cipher:
// 1) shift each character using a repeating key (Vigenere-style) plus its position,
// 2) write each resulting byte as 2 hex digits.
// The output only has 0-9 and A-F, so it never contains the '|' file delimiter.
string UserAuth::encryptPassword(string password) {
    const string key = "MediShare";
    const char hexDigits[] = "0123456789ABCDEF";
    string result = "";
    for (size_t i = 0; i < password.length(); i++) {
        unsigned char c = (unsigned char)password[i];
        unsigned char k = (unsigned char)key[i % key.length()];
        unsigned char enc = (unsigned char)((c + k + i * 7) % 256);
        result += hexDigits[enc / 16];
        result += hexDigits[enc % 16];
    }
    return result;
}

string UserAuth::getCurrentRole() const {
    if (!isLoggedIn()) return "";
    return currentUser->role;
}

bool UserAuth::isLoggedIn() const { return currentUser != nullptr; }

string UserAuth::getCurrentUsername() const {
    return isLoggedIn() ? currentUser->username : "";
}

bool UserAuth::isLocked() const { return failedAttempts >= MAX_ATTEMPTS; }

void UserAuth::resetAttempts() { failedAttempts = 0; }

bool UserAuth::addAccountFromFile(string username, string encryptedPassword, string role) {
    if (username.empty() || encryptedPassword.empty() || !isValidRole(role)) return false;
    if (findAccount(username) != nullptr) return false;
    Account* acc = new Account(username, encryptedPassword, role);
    acc->next = head;
    head = acc;
    return true;
}

const Account* UserAuth::getHead() const { return head; }
