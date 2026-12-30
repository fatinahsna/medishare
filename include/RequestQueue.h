#ifndef REQUESTQUEUE_H
#define REQUESTQUEUE_H

#include <string>
using namespace std;

// One medicine request from a clinic
struct Request {
    int requestID;
    int clinicID;
    string medicineName;
    int quantityRequested;
    int quantityFulfilled;
    string status;   // Pending / Approved / Partially Fulfilled / Rejected

    Request();
    Request(int reqID, int cID, string medName, int qtyReq);
};

// Node of the linked queue
struct RequestNode {
    Request data;
    RequestNode* next;
    RequestNode(Request r) : data(r), next(nullptr) {}
};

// Request Queue ADT (Linked Queue, pointer-based, FIFO)
class RequestQueue {
private:
    RequestNode* front;   // first request (served next)
    RequestNode* rear;    // last request (newest)
    int size;
    int nextRequestID;    // auto-generates unique request IDs

public:
    RequestQueue();
    ~RequestQueue();
    RequestQueue(const RequestQueue&) = delete;             // prevents double free
    RequestQueue& operator=(const RequestQueue&) = delete;

    // Adds a request to the rear with status Pending.
    // The caller must first check with ClinicList that clinicID is a verified clinic.
    bool enqueue(Request request);

    Request dequeue();          // removes and returns the front request
    Request peek() const;       // returns the front request without removing it
    bool isEmpty() const;
    int getSize() const;
    void display() const;       // shows all pending requests, front to rear

    // Extra helpers used by other modules
    int generateRequestID();                       // gives the next unique ID
    void setNextRequestID(int id);                 // used after loading from file
    const RequestNode* getFrontNode() const;       // lets FileManager save in order
};

#endif
