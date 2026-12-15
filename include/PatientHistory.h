#pragma once

#include "Patient.h"

#include <cstddef>
#include <iosfwd>
#include <string>

enum class HistoryStatus { SERVED, CANCELLED };

struct HistoryNode {
    Patient patient;
    int doctorId;
    bool isUrgent;
    HistoryStatus status;
    std::string timestamp;
    HistoryNode* next;

    HistoryNode(const Patient& patient, int doctorId, bool isUrgent,
                HistoryStatus status, const std::string& timestamp);
};

class PatientHistory {
public:
    PatientHistory();
    ~PatientHistory();
    PatientHistory(const PatientHistory&) = delete;
    PatientHistory& operator=(const PatientHistory&) = delete;

    void add(const Patient& patient, int doctorId, bool isUrgent,
             HistoryStatus status, const std::string& timestamp);
    bool removeLatest(const std::string& token, HistoryStatus status);
    std::size_t countForDoctorOnDate(int doctorId, HistoryStatus status,
                                     const std::string& date) const;
    void display() const;
    void writeRecords(std::ostream& output) const;
    void clear();

private:
    HistoryNode* front;
    HistoryNode* rear;
};
