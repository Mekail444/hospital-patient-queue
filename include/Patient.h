#pragma once

#include <string>

class Patient {
public:
    Patient();
    Patient(const std::string& token, const std::string& name);

    const std::string& getToken() const;
    const std::string& getName() const;

private:
    std::string token;
    std::string name;
};
