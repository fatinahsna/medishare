#ifndef CLINICLIST_H
#define CLINICLIST_H
#include <string>
#include "Models.h"

class ClinicList {
private:
    struct Node {
        Clinic data;
        Node* next;
    };
    Node* head;
    int size;

    static bool isValid(const Clinic& c);
    static Node* mergeSort(Node* first);
    static Node* merge(Node* a, Node* b);

    friend class FileManager;

public:
    ClinicList();
    ~ClinicList();
    ClinicList(const ClinicList&) = delete;             // prevents double free
    ClinicList& operator=(const ClinicList&) = delete;

    bool addClinic(Clinic clinic);
    bool editClinic(int clinicID, Clinic updated);
    bool deleteClinic(int clinicID);
    bool verifyClinic(int clinicID);
    Clinic* searchByName(string keyword);               // Linear Search
    Clinic* searchByID(int clinicID);                   // Linear Search
    void sortByName();                                  // Merge Sort
    void display();
    int getSize();
    bool isEmpty();
};

#endif
