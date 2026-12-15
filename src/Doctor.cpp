#include "Doctor.h"

Doctor::Doctor() : id(0), name() {
}

Doctor::Doctor(int id, const std::string& name) : id(id), name(name) {
}

int Doctor::getId() const {
    return id;
}

const std::string& Doctor::getName() const {
    return name;
}

PatientQueue& Doctor::getUrgentQueue() {
    return urgentQueue;
}

PatientQueue& Doctor::getNormalQueue() {
    return normalQueue;
}

const PatientQueue& Doctor::getUrgentQueue() const {
    return urgentQueue;
}

const PatientQueue& Doctor::getNormalQueue() const {
    return normalQueue;
}
