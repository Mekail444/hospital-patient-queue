#pragma once

#include "Doctor.h"
#include "FileManager.h"
#include "PatientHistory.h"
#include "UndoManager.h"

#include <string>

class ClinicSystem
{
public:
    ClinicSystem();

    bool registerPatient(const std::string &name, int doctorId, bool isUrgent);
    bool callNextPatient(int doctorId);
    bool searchPatient(const std::string &token) const;
    bool cancelPatient(const std::string &token);
    bool transferPatient(const std::string &token, int destinationDoctorId);
    bool undoLastAction();
    void displayHistory() const;
    void generateDailyReport() const;
    bool saveRecords() const;
    void displayDoctorQueues(int doctorId) const;
    void displayAllDoctorQueues() const;

private:
    Doctor doctors[3];
    UndoManager undoManager;
    PatientHistory history;
    FileManager fileManager;
    int nextTokenNumber;

    Doctor *getDoctorById(int doctorId);
    const Doctor *getDoctorById(int doctorId) const;
    bool findWaitingPatient(const std::string &token, int &doctorId,
                            bool &isUrgent, Patient &patient,
                            std::size_t &position) const;
    PatientQueue *getQueue(int doctorId, bool isUrgent);
    std::string getCurrentTimestamp() const;
    std::string getCurrentDate() const;
    std::string generateToken();
};
