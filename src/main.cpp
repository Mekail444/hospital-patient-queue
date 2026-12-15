#include "ClinicSystem.h"

#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

namespace {

int readInteger(const std::string& prompt) {
    int value = 0;
    while (true) {
        std::cout << prompt;
        if (std::cin >> value) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return value;
        }

        if (std::cin.eof() || std::cin.bad()) {
            throw std::runtime_error("Console input closed.");
        }
        std::cout << "Please enter a number.\n";
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
}

void showMenu() {
    std::cout << "\n=== Hospital Patient Queue Management System ===\n"
              << "1. Register patient\n"
              << "2. Display one doctor's queues\n"
              << "3. Display all doctor queues\n"
              << "4. Call next patient\n"
              << "5. Search for waiting patient\n"
              << "6. Cancel waiting patient\n"
              << "7. Transfer waiting patient\n"
              << "8. Undo last action\n"
              << "9. View patient history\n"
              << "10. Generate daily report\n"
              << "11. Save records\n"
              << "12. Exit\n";
}

bool readPriority() {
    while (true) {
        const int priority = readInteger("Priority (1 = urgent, 2 = normal): ");
        if (priority == 1) {
            return true;
        }
        if (priority == 2) {
            return false;
        }
        std::cout << "Choose 1 for urgent or 2 for normal.\n";
    }
}

void registerPatient(ClinicSystem& clinic) {
    std::string name;
    do {
        std::cout << "Patient name: ";
        if (!std::getline(std::cin, name)) {
            throw std::runtime_error("Console input closed.");
        }
        if (name.empty()) {
            std::cout << "Patient name cannot be empty.\n";
        } else if (name.find('|') != std::string::npos) {
            std::cout << "Patient name cannot contain the | character.\n";
            name.clear();
        }
    } while (name.empty());

    const int doctorId = readInteger("Doctor number (1-3): ");
    const bool isUrgent = readPriority();
    clinic.registerPatient(name, doctorId, isUrgent);
}

std::string readToken(const std::string& prompt) {
    std::string token;
    do {
        std::cout << prompt;
        if (!std::getline(std::cin, token)) {
            throw std::runtime_error("Console input closed.");
        }
        if (token.empty()) {
            std::cout << "Token cannot be empty.\n";
        }
    } while (token.empty());

    return token;
}

} // namespace

int main() try {
    ClinicSystem clinic;
    bool isRunning = true;

    while (isRunning) {
        showMenu();
        const int choice = readInteger("Choose an option: ");

        switch (choice) {
        case 1:
            registerPatient(clinic);
            break;
        case 2:
            clinic.displayDoctorQueues(readInteger("Doctor number (1-3): "));
            break;
        case 3:
            clinic.displayAllDoctorQueues();
            break;
        case 4:
            clinic.callNextPatient(readInteger("Doctor number (1-3): "));
            break;
        case 5:
            clinic.searchPatient(readToken("Token: "));
            break;
        case 6:
            clinic.cancelPatient(readToken("Token to cancel: "));
            break;
        case 7:
            {
                const std::string token = readToken("Token to transfer: ");
                const int destinationDoctorId =
                    readInteger("Destination doctor number (1-3): ");
                clinic.transferPatient(token, destinationDoctorId);
            }
            break;
        case 8:
            clinic.undoLastAction();
            break;
        case 9:
            clinic.displayHistory();
            break;
        case 10:
            clinic.generateDailyReport();
            break;
        case 11:
            if (clinic.saveRecords()) {
                std::cout << "Records saved.\n";
            }
            break;
        case 12:
            if (!clinic.saveRecords()) {
                std::cout << "Exit cancelled. Resolve the save error and retry.\n";
                break;
            }
            isRunning = false;
            std::cout << "Goodbye.\n";
            break;
        default:
            std::cout << "Choose a number from 1 to 12.\n";
            break;
        }
    }

    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
