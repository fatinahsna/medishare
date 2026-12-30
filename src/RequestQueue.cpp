#include "RequestQueue.h"
#include <iostream>
#include <iomanip>
#include <stdexcept>
using namespace std;

// ---------- Request ----------
Request::Request()
    : requestID(0), clinicID(0), medicineName(""),
      quantityRequested(0), quantityFulfilled(0), status("Pending") {}

Request::Request(int reqID, int cID, string medName, int qtyReq)
    : requestID(reqID), clinicID(cID), medicineName(medName),
      quantityRequested(qtyReq), quantityFulfilled(0), status("Pending") {}

// ---------- RequestQueue ----------
RequestQueue::RequestQueue() : front(nullptr), rear(nullptr), size(0), nextRequestID(1) {}

RequestQueue::~RequestQueue() {
    while (front != nullptr) {
        RequestNode* temp = front;
        front = front->next;
        delete temp;
    }
    rear = nullptr;
}

bool RequestQueue::enqueue(Request request) {
    // Validation
    if (request.clinicID <= 0) {
        cout << "Error: Invalid clinic ID.\n";
        return false;
    }
    if (request.quantityRequested <= 0) {
        cout << "Error: Quantity requested must be greater than 0.\n";
        return false;
    }
    if (request.medicineName.empty()) {
        cout << "Error: Medicine name cannot be empty.\n";
        return false;
    }
    if (request.requestID <= 0)
        request.requestID = generateRequestID();
    else if (request.requestID >= nextRequestID)
        nextRequestID = request.requestID + 1;

    request.status = "Pending";
    request.quantityFulfilled = 0;

    RequestNode* newNode = new RequestNode(request);
    if (rear == nullptr) {          // empty queue
        front = rear = newNode;
    } else {
        rear->next = newNode;       // link behind the current rear
        rear = newNode;
    }
    size++;
    return true;
}

Request RequestQueue::dequeue() {
    if (isEmpty())
        throw runtime_error("Queue is empty. No request to dequeue.");
    RequestNode* temp = front;
    Request r = temp->data;
    front = front->next;
    if (front == nullptr) rear = nullptr;   // queue became empty
    delete temp;
    size--;
    return r;
}

Request RequestQueue::peek() const {
    if (isEmpty())
        throw runtime_error("Queue is empty. No request to peek.");
    return front->data;
}

bool RequestQueue::isEmpty() const { return front == nullptr; }

int RequestQueue::getSize() const { return size; }

void RequestQueue::display() const {
    if (isEmpty()) {
        cout << "No pending requests.\n";
        return;
    }
    cout << left << setw(6) << "No." << setw(8) << "ReqID" << setw(9) << "Clinic"
         << setw(22) << "Medicine" << setw(10) << "Qty" << "Status\n";
    cout << string(65, '-') << "\n";
    int pos = 1;
    for (RequestNode* cur = front; cur != nullptr; cur = cur->next, pos++) {
        cout << left << setw(6) << pos << setw(8) << cur->data.requestID
             << setw(9) << cur->data.clinicID << setw(22) << cur->data.medicineName
             << setw(10) << cur->data.quantityRequested << cur->data.status << "\n";
    }
    cout << "Total pending requests: " << size << "\n";
}

int RequestQueue::generateRequestID() { return nextRequestID++; }

void RequestQueue::setNextRequestID(int id) { if (id > nextRequestID) nextRequestID = id; }

const RequestNode* RequestQueue::getFrontNode() const { return front; }
