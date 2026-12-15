#pragma once

#include "Patient.h"

#include <cstddef>
#include <string>

enum class UndoActionType {
    REGISTER,
    CANCEL,
    TRANSFER,
    CALL_NEXT
};

struct UndoAction {
    UndoActionType type;
    Patient patient;
    int originalDoctorId;
    bool isUrgent;
    std::size_t originalPosition;
    int destinationDoctorId;
    std::string historyTimestamp;

    UndoAction();
    UndoAction(UndoActionType type, const Patient& patient, int originalDoctorId,
               bool isUrgent, std::size_t originalPosition,
               int destinationDoctorId = 0,
               const std::string& historyTimestamp = "");
};

class UndoManager {
public:
    UndoManager();
    ~UndoManager();

    UndoManager(const UndoManager&) = delete;
    UndoManager& operator=(const UndoManager&) = delete;

    void push(const UndoAction& action);
    bool pop(UndoAction& action);
    bool peek(UndoAction& action) const;
    bool isEmpty() const;

private:
    struct UndoActionNode;

    UndoActionNode* top;

    void clear();
};
