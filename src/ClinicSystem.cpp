#include "ClinicSystem.h"

#include "Patient.h"

#include <iomanip>
#include <iostream>
#include <sstream>
#include <ctime>
#include <stdexcept>

ClinicSystem::ClinicSystem()
    : doctors{Doctor(1, "Dr. Ahmed"), Doctor(2, "Dr. Fatima"),
              Doctor(3, "Dr. Khan")},
      nextTokenNumber(1) {
    if (!fileManager.load(doctors, history, nextTokenNumber)) {
        throw std::runtime_error("Could not load clinic records safely.");
    }
}

bool ClinicSystem::registerPatient(const std::string& name, int doctorId, bool isUrgent) {
    Doctor* doctor = getDoctorById(doctorId);
    if (doctor == nullptr) {
        std::cout << "Invalid doctor number.\n";
        return false;
    }

    Patient patient(generateToken(), name);
    PatientQueue& queue = isUrgent ? doctor->getUrgentQueue() : doctor->getNormalQueue();
    const std::size_t position = queue.getCount();
    if (isUrgent) {
        doctor->getUrgentQueue().enqueue(patient);
    } else {
        doctor->getNormalQueue().enqueue(patient);
    }
    if (!saveRecords()) {
        Patient removed;
        std::size_t removedPosition = 0;
        queue.removeByToken(patient.getToken(), removed, removedPosition);
        --nextTokenNumber;
        return false;
    }
    undoManager.push(UndoAction(UndoActionType::REGISTER, patient, doctorId,
                                isUrgent, position));

    std::cout << "Patient registered. Token: " << patient.getToken() << " | "
              << (isUrgent ? "Urgent" : "Normal") << " | " << doctor->getName()
              << '\n';
    return true;
}

bool ClinicSystem::callNextPatient(int doctorId) {
    Doctor* doctor = getDoctorById(doctorId);
    if (doctor == nullptr) {
        std::cout << "Invalid doctor number.\n";
        return false;
    }

    Patient patient;
    std::string priority;
    bool isUrgent = false;
    if (doctor->getUrgentQueue().dequeue(patient)) {
        priority = "urgent";
        isUrgent = true;
    } else if (doctor->getNormalQueue().dequeue(patient)) {
        priority = "normal";
    } else {
        std::cout << doctor->getName() << " has no waiting patients.\n";
        return false;
    }

    const std::string timestamp = getCurrentTimestamp();
    history.add(patient, doctorId, isUrgent, HistoryStatus::SERVED, timestamp);
    if (!saveRecords()) {
        history.removeLatest(patient.getToken(), HistoryStatus::SERVED);
        getQueue(doctorId, isUrgent)->insertAt(0, patient);
        return false;
    }
    undoManager.push(UndoAction(UndoActionType::CALL_NEXT, patient, doctorId,
                                isUrgent, 0, 0, timestamp));

    std::cout << "Now serving " << patient.getToken() << " - " << patient.getName()
              << " (" << priority << ") for " << doctor->getName() << ".\n";
    return true;
}

bool ClinicSystem::searchPatient(const std::string& token) const {
    int doctorId = 0;
    bool isUrgent = false;
    Patient patient;
    std::size_t position = 0;

    if (!findWaitingPatient(token, doctorId, isUrgent, patient, position)) {
        std::cout << "No waiting patient was found with token " << token << ".\n";
        return false;
    }

    const Doctor* doctor = getDoctorById(doctorId);
    std::cout << "Patient found:\n"
              << "  Name: " << patient.getName() << '\n'
              << "  Token: " << patient.getToken() << '\n'
              << "  Doctor: " << doctor->getName() << " (" << doctorId << ")\n"
              << "  Priority: " << (isUrgent ? "Urgent" : "Normal") << '\n'
              << "  Queue position: " << (position + 1) << '\n';
    return true;
}

bool ClinicSystem::cancelPatient(const std::string& token) {
    int doctorId = 0;
    bool isUrgent = false;
    Patient foundPatient;
    std::size_t originalPosition = 0;

    if (!findWaitingPatient(token, doctorId, isUrgent, foundPatient, originalPosition)) {
        std::cout << "Cannot cancel: no waiting patient was found with token " << token
                  << ".\n";
        return false;
    }

    Doctor* doctor = getDoctorById(doctorId);
    Patient removedPatient;
    std::size_t removedPosition = 0;
    PatientQueue& queue = isUrgent ? doctor->getUrgentQueue() : doctor->getNormalQueue();

    if (!queue.removeByToken(token, removedPatient, removedPosition)) {
        std::cout << "Cancellation failed: patient queue changed unexpectedly.\n";
        return false;
    }

    const std::string timestamp = getCurrentTimestamp();
    history.add(removedPatient, doctorId, isUrgent, HistoryStatus::CANCELLED, timestamp);
    if (!saveRecords()) {
        history.removeLatest(token, HistoryStatus::CANCELLED);
        queue.insertAt(removedPosition, removedPatient);
        return false;
    }
    undoManager.push(UndoAction(UndoActionType::CANCEL, removedPatient, doctorId,
                                isUrgent, removedPosition, 0, timestamp));

    std::cout << "Cancelled " << removedPatient.getToken() << " - "
              << removedPatient.getName() << " from " << doctor->getName() << "'s "
              << (isUrgent ? "urgent" : "normal") << " queue.\n";
    return true;
}

bool ClinicSystem::transferPatient(const std::string& token, int destinationDoctorId) {
    Doctor* destinationDoctor = getDoctorById(destinationDoctorId);
    if (destinationDoctor == nullptr) {
        std::cout << "Invalid destination doctor number.\n";
        return false;
    }

    int sourceDoctorId = 0;
    bool isUrgent = false;
    Patient foundPatient;
    std::size_t originalPosition = 0;

    if (!findWaitingPatient(token, sourceDoctorId, isUrgent, foundPatient, originalPosition)) {
        std::cout << "Cannot transfer: no waiting patient was found with token " << token
                  << ".\n";
        return false;
    }

    if (sourceDoctorId == destinationDoctorId) {
        std::cout << "Transfer rejected: the patient is already assigned to "
                  << destinationDoctor->getName() << ".\n";
        return false;
    }

    Doctor* sourceDoctor = getDoctorById(sourceDoctorId);
    Patient removedPatient;
    std::size_t removedPosition = 0;
    PatientQueue& sourceQueue =
        isUrgent ? sourceDoctor->getUrgentQueue() : sourceDoctor->getNormalQueue();

    if (!sourceQueue.removeByToken(token, removedPatient, removedPosition)) {
        std::cout << "Transfer failed: patient queue changed unexpectedly.\n";
        return false;
    }

    PatientQueue& destinationQueue = isUrgent ? destinationDoctor->getUrgentQueue()
                                              : destinationDoctor->getNormalQueue();
    destinationQueue.enqueue(removedPatient);
    if (!saveRecords()) {
        Patient removed;
        std::size_t destinationPosition = 0;
        destinationQueue.removeByToken(token, removed, destinationPosition);
        sourceQueue.insertAt(removedPosition, removedPatient);
        return false;
    }
    undoManager.push(UndoAction(UndoActionType::TRANSFER, removedPatient,
                                sourceDoctorId, isUrgent, removedPosition,
                                destinationDoctorId));

    std::cout << "Transferred " << removedPatient.getToken() << " - "
              << removedPatient.getName() << " from " << sourceDoctor->getName()
              << " to " << destinationDoctor->getName() << " as "
              << (isUrgent ? "urgent" : "normal") << ".\n";
    return true;
}

bool ClinicSystem::undoLastAction() {
    UndoAction action;
    if (!undoManager.peek(action)) {
        std::cout << "No actions are available to undo.\n";
        return false;
    }

    std::size_t destinationPosition = 0;
    bool wasUndone = false;
    if (action.type == UndoActionType::REGISTER) {
        PatientQueue* queue = getQueue(action.originalDoctorId, action.isUrgent);
        Patient removedPatient;
        std::size_t removedPosition = 0;
        wasUndone = queue != nullptr &&
                    queue->removeByToken(action.patient.getToken(), removedPatient,
                                         removedPosition);
    } else if (action.type == UndoActionType::CANCEL) {
        PatientQueue* queue = getQueue(action.originalDoctorId, action.isUrgent);
        if (queue != nullptr && queue->insertAt(action.originalPosition, action.patient)) {
            wasUndone = history.removeLatest(action.patient.getToken(),
                                             HistoryStatus::CANCELLED);
            if (!wasUndone) {
                Patient removedPatient;
                std::size_t removedPosition = 0;
                queue->removeByToken(action.patient.getToken(), removedPatient,
                                     removedPosition);
            }
        }
    } else if (action.type == UndoActionType::TRANSFER) {
        PatientQueue* sourceQueue = getQueue(action.originalDoctorId, action.isUrgent);
        PatientQueue* destinationQueue =
            getQueue(action.destinationDoctorId, action.isUrgent);

        if (sourceQueue != nullptr && destinationQueue != nullptr &&
            action.originalPosition <= sourceQueue->getCount()) {
            Patient removedPatient;
            if (destinationQueue->removeByToken(action.patient.getToken(), removedPatient,
                                                destinationPosition)) {
                wasUndone = sourceQueue->insertAt(action.originalPosition,
                                                   action.patient);
                if (!wasUndone) {
                    destinationQueue->insertAt(destinationPosition, removedPatient);
                }
            }
        }
    } else if (action.type == UndoActionType::CALL_NEXT) {
        PatientQueue* queue = getQueue(action.originalDoctorId, action.isUrgent);
        if (queue != nullptr && queue->insertAt(0, action.patient)) {
            wasUndone = history.removeLatest(action.patient.getToken(),
                                             HistoryStatus::SERVED);
            if (!wasUndone) {
                Patient removedPatient;
                std::size_t removedPosition = 0;
                queue->removeByToken(action.patient.getToken(), removedPatient,
                                     removedPosition);
            }
        }
    }

    if (!wasUndone) {
        std::cout << "Undo failed because the expected queue state was not found.\n";
        return false;
    }

    if (!saveRecords()) {
        PatientQueue* source = getQueue(action.originalDoctorId, action.isUrgent);
        if (action.type == UndoActionType::REGISTER) {
            source->insertAt(action.originalPosition, action.patient);
        } else {
            Patient removed;
            std::size_t position = 0;
            source->removeByToken(action.patient.getToken(), removed, position);
            if (action.type == UndoActionType::TRANSFER) {
                getQueue(action.destinationDoctorId, action.isUrgent)
                    ->insertAt(destinationPosition, removed);
            } else {
                const auto status = action.type == UndoActionType::CANCEL
                    ? HistoryStatus::CANCELLED : HistoryStatus::SERVED;
                history.add(removed, action.originalDoctorId, action.isUrgent,
                            status, action.historyTimestamp);
            }
        }
        return false;
    }
    UndoAction discardedAction;
    undoManager.pop(discardedAction);
    std::cout << "Undid the last action for " << action.patient.getToken() << " - "
              << action.patient.getName() << ".\n";
    return true;
}

void ClinicSystem::displayHistory() const {
    history.display();
}

void ClinicSystem::generateDailyReport() const {
    const std::string today = getCurrentDate();
    std::cout << "\n=== Daily Doctor-Wise Report (" << today << ") ===\n";
    for (int doctorId = 1; doctorId <= 3; ++doctorId) {
        const Doctor* doctor = getDoctorById(doctorId);
        const std::size_t urgentWaiting = doctor->getUrgentQueue().getCount();
        const std::size_t normalWaiting = doctor->getNormalQueue().getCount();
        std::cout << "Doctor " << doctorId << " - " << doctor->getName() << '\n'
                  << "  Served today: "
                  << history.countForDoctorOnDate(doctorId, HistoryStatus::SERVED, today)
                  << '\n'
                  << "  Cancelled today: "
                  << history.countForDoctorOnDate(doctorId, HistoryStatus::CANCELLED, today)
                  << '\n'
                  << "  Waiting urgent: " << urgentWaiting << '\n'
                  << "  Waiting normal: " << normalWaiting << '\n'
                  << "  Total waiting: " << (urgentWaiting + normalWaiting) << '\n';
    }
}

bool ClinicSystem::saveRecords() const {
    return fileManager.save(doctors, history, nextTokenNumber);
}

void ClinicSystem::displayDoctorQueues(int doctorId) const {
    const Doctor* doctor = getDoctorById(doctorId);
    if (doctor == nullptr) {
        std::cout << "Invalid doctor number.\n";
        return;
    }

    std::cout << "\nDoctor " << doctor->getId() << ": " << doctor->getName() << '\n';
    doctor->getUrgentQueue().display("Urgent");
    doctor->getNormalQueue().display("Normal");
}

void ClinicSystem::displayAllDoctorQueues() const {
    for (int doctorId = 1; doctorId <= 3; ++doctorId) {
        displayDoctorQueues(doctorId);
    }
}

Doctor* ClinicSystem::getDoctorById(int doctorId) {
    if (doctorId < 1 || doctorId > 3) {
        return nullptr;
    }

    return &doctors[doctorId - 1];
}

const Doctor* ClinicSystem::getDoctorById(int doctorId) const {
    if (doctorId < 1 || doctorId > 3) {
        return nullptr;
    }

    return &doctors[doctorId - 1];
}

PatientQueue* ClinicSystem::getQueue(int doctorId, bool isUrgent) {
    Doctor* doctor = getDoctorById(doctorId);
    if (doctor == nullptr) {
        return nullptr;
    }

    return isUrgent ? &doctor->getUrgentQueue() : &doctor->getNormalQueue();
}

std::string ClinicSystem::getCurrentTimestamp() const {
    const std::time_t currentTime = std::time(nullptr);
    std::tm localTime = *std::localtime(&currentTime);
    std::ostringstream output;
    output << std::put_time(&localTime, "%Y-%m-%d %H:%M:%S");
    return output.str();
}

std::string ClinicSystem::getCurrentDate() const {
    return getCurrentTimestamp().substr(0, 10);
}

bool ClinicSystem::findWaitingPatient(const std::string& token, int& doctorId,
                                      bool& isUrgent, Patient& patient,
                                      std::size_t& position) const {
    for (const Doctor& doctor : doctors) {
        if (doctor.getUrgentQueue().findByToken(token, patient, position)) {
            doctorId = doctor.getId();
            isUrgent = true;
            return true;
        }

        if (doctor.getNormalQueue().findByToken(token, patient, position)) {
            doctorId = doctor.getId();
            isUrgent = false;
            return true;
        }
    }

    return false;
}

std::string ClinicSystem::generateToken() {
    std::ostringstream tokenStream;
    tokenStream << 'T' << std::setw(3) << std::setfill('0') << nextTokenNumber;
    ++nextTokenNumber;
    return tokenStream.str();
}
