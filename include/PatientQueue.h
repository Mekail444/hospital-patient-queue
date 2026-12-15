#pragma once

#include "Patient.h"

#include <cstddef>
#include <iosfwd>
#include <string>

struct PatientNode {
    Patient patient;
    PatientNode* next;

    explicit PatientNode(const Patient& patient);
};

class PatientQueue {
public:
    PatientQueue();
    ~PatientQueue();

    PatientQueue(const PatientQueue&) = delete;
    PatientQueue& operator=(const PatientQueue&) = delete;

    void enqueue(const Patient& patient);
    bool dequeue(Patient& patient);
    bool insertAt(std::size_t position, const Patient& patient);
    bool findByToken(const std::string& token, Patient& patient,
                     std::size_t& position) const;
    bool removeByToken(const std::string& token, Patient& patient,
                       std::size_t& position);
    bool isEmpty() const;
    std::size_t getCount() const;
    void display(const std::string& queueName) const;
    void writeRecords(std::ostream& output, int doctorId, bool isUrgent) const;
    void clear();

private:
    PatientNode* front;
    PatientNode* rear;
    std::size_t count;

};
