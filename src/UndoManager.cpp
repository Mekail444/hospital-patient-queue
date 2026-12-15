#include "UndoManager.h"

UndoAction::UndoAction()
    : type(UndoActionType::REGISTER), patient(), originalDoctorId(0),
      isUrgent(false), originalPosition(0), destinationDoctorId(0) {
}

UndoAction::UndoAction(UndoActionType type, const Patient& patient,
                       int originalDoctorId, bool isUrgent,
                       std::size_t originalPosition, int destinationDoctorId,
                       const std::string& historyTimestamp)
    : type(type), patient(patient), originalDoctorId(originalDoctorId),
      isUrgent(isUrgent), originalPosition(originalPosition),
      destinationDoctorId(destinationDoctorId), historyTimestamp(historyTimestamp) {
}

struct UndoManager::UndoActionNode {
    UndoAction action;
    UndoActionNode* next;

    explicit UndoActionNode(const UndoAction& action);
};

UndoManager::UndoActionNode::UndoActionNode(const UndoAction& action)
    : action(action), next(nullptr) {
}

UndoManager::UndoManager() : top(nullptr) {
}

UndoManager::~UndoManager() {
    clear();
}

void UndoManager::push(const UndoAction& action) {
    UndoActionNode* newNode = new UndoActionNode(action);
    newNode->next = top;
    top = newNode;
}

bool UndoManager::pop(UndoAction& action) {
    if (isEmpty()) {
        return false;
    }

    UndoActionNode* nodeToRemove = top;
    action = nodeToRemove->action;
    top = top->next;
    delete nodeToRemove;
    return true;
}

bool UndoManager::peek(UndoAction& action) const {
    if (isEmpty()) {
        return false;
    }

    action = top->action;
    return true;
}

bool UndoManager::isEmpty() const {
    return top == nullptr;
}

void UndoManager::clear() {
    while (top != nullptr) {
        UndoActionNode* nodeToRemove = top;
        top = top->next;
        delete nodeToRemove;
    }
}
