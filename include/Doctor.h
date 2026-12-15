#pragma once

#include "PatientQueue.h"

#include <string>

class Doctor {
public:
    Doctor();
    Doctor(int id, const std::string& name);

    int getId() const;
    const std::string& getName() const;
    PatientQueue& getUrgentQueue();
    PatientQueue& getNormalQueue();
    const PatientQueue& getUrgentQueue() const;
    const PatientQueue& getNormalQueue() const;

private:
    int id;
    std::string name;
    PatientQueue urgentQueue;
    PatientQueue normalQueue;
};
