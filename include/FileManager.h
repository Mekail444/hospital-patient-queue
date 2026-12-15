#pragma once

#include "Doctor.h"
#include "PatientHistory.h"

class FileManager {
public:
    bool save(const Doctor doctors[], const PatientHistory& history,
              int nextTokenNumber) const;
    bool load(Doctor doctors[], PatientHistory& history, int& nextTokenNumber) const;
};
