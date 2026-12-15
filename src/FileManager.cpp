#include "FileManager.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace {

const char* const dataDirectory = "data";
const char* const waitingFile = "data/waiting_patients.txt";
const char* const historyFile = "data/patient_history.txt";
const char* const metadataFile = "data/metadata.txt";

namespace fs = std::filesystem;
const fs::path recordFiles[] = {waitingFile, historyFile, metadataFile};
const fs::path pending = "data/.save-pending";
const fs::path committed = "data/.save-committed";

bool hasRecordFile(const fs::path& path) {
    if (!fs::exists(path)) {
        return false;
    }
    if (!fs::is_regular_file(path)) {
        throw std::runtime_error("Expected a record file at " + path.string());
    }
    return true;
}

fs::path staged(const fs::path& file, const char* suffix) {
    return pending / (file.filename().string() + suffix);
}

// Backups are consumed only after their originals are back in place.
// Repeating recovery after a lock or interruption is safe.
void rollback() {
    if (!fs::exists(pending)) {
        return;
    }
    for (const auto& file : recordFiles) {
        const auto backup = staged(file, ".old");
        if (hasRecordFile(backup)) {
            fs::remove(file);
            fs::rename(backup, file);
        } else if (hasRecordFile(staged(file, ".absent"))) {
            fs::remove(file);
        }
    }
    fs::remove_all(pending);
}

void recover() {
    rollback();
    fs::remove_all(committed);
    for (const auto& file : recordFiles) {
        const fs::path backup = file.string() + ".bak";
        if (hasRecordFile(backup)) {
            if (hasRecordFile(file)) {
                fs::remove(backup);
            } else {
                fs::rename(backup, file);
            }
        }
    }
}

bool splitRecord(const std::string& line, std::string fields[], int expectedCount) {
    std::istringstream input(line);
    for (int index = 0; index < expectedCount; ++index) {
        if (!std::getline(input, fields[index], '|') || fields[index].empty()) {
            return false;
        }
    }
    std::string extra;
    return !std::getline(input, extra, '|');
}

bool parsePositiveInt(const std::string& value, int& result) {
    try {
        std::size_t used = 0;
        result = std::stoi(value, &used);
        return used == value.size() && result > 0;
    } catch (...) {
        return false;
    }
}

int tokenNumber(const std::string& token) {
    if (token.size() < 2 || token[0] != 'T') {
        return 0;
    }
    int number = 0;
    return parsePositiveInt(token.substr(1), number) ? number : 0;
}

bool existsInQueues(const Doctor doctors[], const std::string& token) {
    Patient patient;
    std::size_t position = 0;
    for (int index = 0; index < 3; ++index) {
        if (doctors[index].getUrgentQueue().findByToken(token, patient, position) ||
            doctors[index].getNormalQueue().findByToken(token, patient, position)) {
            return true;
        }
    }
    return false;
}

} // namespace

bool FileManager::save(const Doctor doctors[], const PatientHistory& history,
                       int nextTokenNumber) const {
    try {
        fs::create_directories(dataDirectory);
        recover();
        fs::create_directory(pending);
        std::ofstream waitingOutput(staged(waitingFile, ".new"));
        std::ofstream historyOutput(staged(historyFile, ".new"));
        std::ofstream metadataOutput(staged(metadataFile, ".new"));
        for (int index = 0; index < 3; ++index) {
            doctors[index].getUrgentQueue().writeRecords(waitingOutput, index + 1, true);
            doctors[index].getNormalQueue().writeRecords(waitingOutput, index + 1, false);
        }
        history.writeRecords(historyOutput);
        metadataOutput << "NEXT_TOKEN|" << nextTokenNumber << '\n';
        waitingOutput.close();
        historyOutput.close();
        metadataOutput.close();
        if (!waitingOutput || !historyOutput || !metadataOutput) {
            throw std::runtime_error("Could not write staged records.");
        }

        for (const auto& file : recordFiles) {
            if (hasRecordFile(file)) {
                fs::rename(file, staged(file, ".old"));
            } else {
                std::ofstream absent(staged(file, ".absent"));
                absent.close();
                if (!absent) {
                    throw std::runtime_error("Could not record missing original.");
                }
            }
            fs::rename(staged(file, ".new"), file);
        }
        // This directory rename commits all three replacements together.
        fs::rename(pending, committed);
        std::error_code cleanupError;
        fs::remove_all(committed, cleanupError);
        return true;
    } catch (const std::exception& error) {
        std::cerr << "Save failed: " << error.what() << '\n';
        try {
            rollback();
        } catch (const std::exception& recoveryError) {
            std::cerr << "Recovery pending: " << recoveryError.what() << '\n';
        }
        return false;
    }
}

bool FileManager::load(Doctor doctors[], PatientHistory& history,
                       int& nextTokenNumber) const {
    try {
        recover();
    } catch (const std::exception& error) {
        std::cerr << "Recovery failed: " << error.what() << '\n';
        return false;
    }
    std::ifstream waitingInput(waitingFile);
    std::ifstream historyInput(historyFile);
    std::ifstream metadataInput(metadataFile);
    if ((!waitingInput && hasRecordFile(waitingFile)) ||
        (!historyInput && hasRecordFile(historyFile)) ||
        (!metadataInput && hasRecordFile(metadataFile))) {
        return false;
    }

    for (int index = 0; index < 3; ++index) {
        doctors[index].getUrgentQueue().clear();
        doctors[index].getNormalQueue().clear();
    }
    history.clear();
    int highestToken = 0;
    int loadedNextToken = 1;
    bool hadMalformedRecord = false;

    std::string line;
    while (std::getline(waitingInput, line)) {
        std::string fields[4];
        int doctorId = 0;
        if (!splitRecord(line, fields, 4) || !parsePositiveInt(fields[2], doctorId) ||
            doctorId > 3 || (fields[3] != "U" && fields[3] != "N") ||
            existsInQueues(doctors, fields[0])) {
            hadMalformedRecord = true;
            continue;
        }
        Patient patient(fields[0], fields[1]);
        if (fields[3] == "U") {
            doctors[doctorId - 1].getUrgentQueue().enqueue(patient);
        } else {
            doctors[doctorId - 1].getNormalQueue().enqueue(patient);
        }
        const int number = tokenNumber(fields[0]);
        if (number > highestToken) {
            highestToken = number;
        }
    }

    while (std::getline(historyInput, line)) {
        std::string fields[6];
        int doctorId = 0;
        if (!splitRecord(line, fields, 6) || !parsePositiveInt(fields[2], doctorId) ||
            doctorId > 3 || (fields[3] != "U" && fields[3] != "N") ||
            (fields[4] != "SERVED" && fields[4] != "CANCELLED")) {
            hadMalformedRecord = true;
            continue;
        }
        history.add(Patient(fields[0], fields[1]), doctorId, fields[3] == "U",
                    fields[4] == "SERVED" ? HistoryStatus::SERVED : HistoryStatus::CANCELLED,
                    fields[5]);
        const int number = tokenNumber(fields[0]);
        if (number > highestToken) {
            highestToken = number;
        }
    }

    if (std::getline(metadataInput, line)) {
        std::string fields[2];
        if (!splitRecord(line, fields, 2) || fields[0] != "NEXT_TOKEN" ||
            !parsePositiveInt(fields[1], loadedNextToken)) {
            hadMalformedRecord = true;
        }
    }

    if (waitingInput.bad() || historyInput.bad() || metadataInput.bad()) {
        return false;
    }
    nextTokenNumber = loadedNextToken > highestToken ? loadedNextToken : highestToken + 1;
    if (hadMalformedRecord) {
        std::cout << "Some malformed saved records were skipped.\n";
    }
    return true;
}
