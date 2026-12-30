#include "ClinicList.h"
#include <cctype>
#include <iostream>
using namespace std;
// Lowercase copy, so searching and sorting ignore capital letters
static string toLowerText(string text) {
    for (size_t i = 0; i < text.length(); i++)
        text[i] = (char)tolower((unsigned char)text[i]);
    return text;
}

// Manual substring check
static bool containsText(const string& text, const string& key) {
    for (size_t i = 0; i + key.length() <= text.length(); i++) {
        size_t j = 0;
        while (j < key.length() && text[i + j] == key[j]) j++;
        if (j == key.length()) return true;
    }
    return false;
}

ClinicList::ClinicList() : head(nullptr), size(0) {}

ClinicList::~ClinicList() {
    while (head != nullptr) {
        Node* temp = head;
        head = head->next;
        delete temp;
    }
}

bool ClinicList::isValid(const Clinic& c) {
    return !c.name.empty() && !c.contactNumber.empty() &&
           (c.type == "Clinic" || c.type == "Individual");
}

bool ClinicList::addClinic(Clinic clinic) {
    if (clinic.clinicID <= 0 || searchByID(clinic.clinicID) != nullptr) return false;
    if (!isValid(clinic)) return false;

    clinic.verified = false;
    Node* node = new Node{clinic, nullptr};
    if (head == nullptr) {
        head = node;
    } else {
        Node* cur = head;
        while (cur->next != nullptr)
            cur = cur->next;

        cur->next = node;
    }
    size++;
    return true;
}

bool ClinicList::editClinic(int clinicID, Clinic updated) {
    Clinic* clinic = searchByID(clinicID);
    if (clinic == nullptr || !isValid(updated))
        return false;
    updated.clinicID = clinicID;            // ID cannot be changed
    updated.verified = clinic->verified;    // only verifyClinic changes this
    *clinic = updated;
    return true;
}

bool ClinicList::deleteClinic(int clinicID) {
    Node* prev = nullptr;
    Node* cur = head;
    while (cur != nullptr && cur->data.clinicID != clinicID) {
        prev = cur;
        cur = cur->next;
    }
    if (cur == nullptr) return false;

    if (prev == nullptr) head = cur->next;
    else prev->next = cur->next;
    delete cur;
    size--;
    return true;
}

bool ClinicList::verifyClinic(int clinicID) {
    Clinic* clinic = searchByID(clinicID);
    if (clinic == nullptr || clinic->verified) return false;
    clinic->verified = true;
    return true;
}

Clinic* ClinicList::searchByName(string keyword) {
    if (keyword.empty()) return nullptr;
    string key = toLowerText(keyword);
    for (Node* cur = head; cur != nullptr; cur = cur->next)
        if (containsText(toLowerText(cur->data.name), key)) return &cur->data;
    return nullptr;
}

Clinic* ClinicList::searchByID(int clinicID) {
    for (Node* cur = head; cur != nullptr; cur = cur->next)
        if (cur->data.clinicID == clinicID) return &cur->data;
    return nullptr;
}

// Merges two sorted lists by relinking nodes
ClinicList::Node* ClinicList::merge(Node* a, Node* b) {
    Node* result = nullptr;
    Node** tail = &result;
    while (a != nullptr && b != nullptr) {
        Node*& smaller =
            (toLowerText(a->data.name) <= toLowerText(b->data.name)) ? a : b;
        *tail = smaller;
        tail = &smaller->next;
        smaller = smaller->next;
    }
    *tail = (a != nullptr) ? a : b;
    return result;
}

ClinicList::Node* ClinicList::mergeSort(Node* first) {
    if (first == nullptr || first->next == nullptr) return first;

    Node* slow = first;
    Node* fast = first->next;
    while (fast != nullptr && fast->next != nullptr) {
        slow = slow->next;
        fast = fast->next->next;
    }
    Node* second = slow->next;
    slow->next = nullptr;

    return merge(mergeSort(first), mergeSort(second));
}

void ClinicList::sortByName() {
    head = mergeSort(head);
}

void ClinicList::display() {
    if (isEmpty()) {
        cout << "The clinic list is empty.\n";
        return;
    }
    for (Node* cur = head; cur != nullptr; cur = cur->next) {
        const Clinic& c = cur->data;
        cout << "ID: " << c.clinicID << " | " << c.name << " | Type: " << c.type
             << " | Location: " << c.location << " | Contact: " << c.contactNumber
             << " | Verified: " << (c.verified ? "Yes" : "No") << '\n';
    }
}

int ClinicList::getSize() { return size; }

bool ClinicList::isEmpty() { return head == nullptr; }
