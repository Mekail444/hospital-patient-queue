#include "PatientHistory.h"

#include <iostream>
#include <ostream>

HistoryNode::HistoryNode(const Patient& patient, int doctorId, bool isUrgent,
                         HistoryStatus status, const std::string& timestamp)
    : patient(patient), doctorId(doctorId), isUrgent(isUrgent), status(status),
      timestamp(timestamp), next(nullptr) {
}

PatientHistory::PatientHistory() : front(nullptr), rear(nullptr) {
}

PatientHistory::~PatientHistory() {
    clear();
}

void PatientHistory::add(const Patient& patient, int doctorId, bool isUrgent,
                         HistoryStatus status, const std::string& timestamp) {
    HistoryNode* newNode = new HistoryNode(patient, doctorId, isUrgent, status, timestamp);
    if (rear == nullptr) {
        front = newNode;
        rear = newNode;
    } else {
        rear->next = newNode;
        rear = newNode;
    }
}

bool PatientHistory::removeLatest(const std::string& token, HistoryStatus status) {
    HistoryNode* previous = nullptr;
    HistoryNode* current = front;
    HistoryNode* match = nullptr;
    HistoryNode* previousMatch = nullptr;

    while (current != nullptr) {
        if (current->patient.getToken() == token && current->status == status) {
            match = current;
            previousMatch = previous;
        }
        previous = current;
        current = current->next;
    }

    if (match == nullptr) {
        return false;
    }

    if (previousMatch == nullptr) {
        front = match->next;
    } else {
        previousMatch->next = match->next;
    }
    if (match == rear) {
        rear = previousMatch;
    }
    delete match;
    return true;
}

std::size_t PatientHistory::countForDoctorOnDate(int doctorId, HistoryStatus status,
                                                  const std::string& date) const {
    std::size_t total = 0;
    const HistoryNode* current = front;
    while (current != nullptr) {
        if (current->doctorId == doctorId && current->status == status &&
            current->timestamp.compare(0, date.size(), date) == 0) {
            ++total;
        }
        current = current->next;
    }
    return total;
}

void PatientHistory::display() const {
    if (front == nullptr) {
        std::cout << "No served or cancelled patient history is available.\n";
        return;
    }

    std::cout << "\n=== Patient History ===\n";
    const HistoryNode* current = front;
    while (current != nullptr) {
        std::cout << current->timestamp << " | " << current->patient.getToken()
                  << " | " << current->patient.getName() << " | Doctor "
                  << current->doctorId << " | "
                  << (current->isUrgent ? "Urgent" : "Normal") << " | "
                  << (current->status == HistoryStatus::SERVED ? "Served" : "Cancelled")
                  << '\n';
        current = current->next;
    }
}

void PatientHistory::writeRecords(std::ostream& output) const {
    const HistoryNode* current = front;
    while (current != nullptr) {
        output << current->patient.getToken() << '|' << current->patient.getName()
               << '|' << current->doctorId << '|' << (current->isUrgent ? 'U' : 'N')
               << '|' << (current->status == HistoryStatus::SERVED ? "SERVED" : "CANCELLED")
               << '|' << current->timestamp << '\n';
        current = current->next;
    }
}

void PatientHistory::clear() {
    while (front != nullptr) {
        HistoryNode* nodeToRemove = front;
        front = front->next;
        delete nodeToRemove;
    }
    rear = nullptr;
}
