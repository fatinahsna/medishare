#ifndef USERAUTH_H
#define USERAUTH_H

#include <string>
using namespace std;

// Node of the singly linked list of accounts
struct Account {
    string username;
    string encryptedPassword;
    string role;        // Admin / Donor / Clinic
    Account* next;
    Account(string u, string p, string r) : username(u), encryptedPassword(p), role(r), next(nullptr) {}
};

// User Auth ADT (Linked List of Accounts)
class UserAuth {
private:
    Account* head;
    Account* currentUser;   // nullptr when nobody is logged in
    int failedAttempts;     // failed login tries in a row
    static const int MAX_ATTEMPTS = 3;

    Account* findAccount(const string& username) const;   // linear search
    bool isValidRole(const string& role) const;

public:
    UserAuth();
    ~UserAuth();
    UserAuth(const UserAuth&) = delete;                     // prevents double free
    UserAuth& operator=(const UserAuth&) = delete;

    bool registerUser(string username, string password, string role);
    bool login(string username, string password);
    void logout();
    string encryptPassword(string password);
    string getCurrentRole() const;
    bool isLoggedIn() const;

    // Extra helpers used by other modules
    string getCurrentUsername() const;
    bool isLocked() const;          // true after 3 failed tries
    void resetAttempts();
    // Used by FileManager: add an account whose password is already encrypted
    bool addAccountFromFile(string username, string encryptedPassword, string role);
    const Account* getHead() const; // lets FileManager save all accounts
};

#endif
