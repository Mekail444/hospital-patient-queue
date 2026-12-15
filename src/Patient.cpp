#include "Patient.h"

Patient::Patient() : token(), name() {
}

Patient::Patient(const std::string& token, const std::string& name)
    : token(token), name(name) {
}

const std::string& Patient::getToken() const {
    return token;
}

const std::string& Patient::getName() const {
    return name;
}
