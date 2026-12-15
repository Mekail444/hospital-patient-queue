#include "PatientQueue.h"

#include <iostream>

PatientNode::PatientNode(const Patient& patient) : patient(patient), next(nullptr) {
}

PatientQueue::PatientQueue() : front(nullptr), rear(nullptr), count(0) {
}

PatientQueue::~PatientQueue() {
    clear();
}

void PatientQueue::enqueue(const Patient& patient) {
    PatientNode* newNode = new PatientNode(patient);

    if (isEmpty()) {
        front = newNode;
        rear = newNode;
    } else {
        rear->next = newNode;
        rear = newNode;
    }

    ++count;
}

bool PatientQueue::dequeue(Patient& patient) {
    if (isEmpty()) {
        return false;
    }

    PatientNode* nodeToRemove = front;
    patient = nodeToRemove->patient;
    front = front->next;

    if (front == nullptr) {
        rear = nullptr;
    }

    delete nodeToRemove;
    --count;
    return true;
}

bool PatientQueue::insertAt(std::size_t position, const Patient& patient) {
    if (position > count) {
        return false;
    }

    if (position == count) {
        enqueue(patient);
        return true;
    }

    PatientNode* newNode = new PatientNode(patient);
    if (position == 0) {
        newNode->next = front;
        front = newNode;
        if (rear == nullptr) {
            rear = newNode;
        }
    } else {
        PatientNode* previous = front;
        for (std::size_t index = 1; index < position; ++index) {
            previous = previous->next;
        }

        newNode->next = previous->next;
        previous->next = newNode;
    }

    ++count;
    return true;
}

bool PatientQueue::findByToken(const std::string& token, Patient& patient,
                               std::size_t& position) const {
    const PatientNode* current = front;
    position = 0;

    while (current != nullptr) {
        if (current->patient.getToken() == token) {
            patient = current->patient;
            return true;
        }

        current = current->next;
        ++position;
    }

    return false;
}

bool PatientQueue::removeByToken(const std::string& token, Patient& patient,
                                 std::size_t& position) {
    PatientNode* previous = nullptr;
    PatientNode* current = front;
    position = 0;

    while (current != nullptr && current->patient.getToken() != token) {
        previous = current;
        current = current->next;
        ++position;
    }

    if (current == nullptr) {
        return false;
    }

    patient = current->patient;
    if (previous == nullptr) {
        front = current->next;
    } else {
        previous->next = current->next;
    }

    if (current == rear) {
        rear = previous;
    }

    delete current;
    --count;

    if (front == nullptr) {
        rear = nullptr;
    }

    return true;
}

bool PatientQueue::isEmpty() const {
    return front == nullptr;
}

std::size_t PatientQueue::getCount() const {
    return count;
}

void PatientQueue::display(const std::string& queueName) const {
    std::cout << "  " << queueName << " queue (" << count << "):";

    if (isEmpty()) {
        std::cout << " empty\n";
        return;
    }

    std::cout << '\n';
    const PatientNode* current = front;
    while (current != nullptr) {
        std::cout << "    " << current->patient.getToken() << " - "
                  << current->patient.getName() << '\n';
        current = current->next;
    }
}

void PatientQueue::writeRecords(std::ostream& output, int doctorId,
                                bool isUrgent) const {
    const PatientNode* current = front;
    while (current != nullptr) {
        output << current->patient.getToken() << '|' << current->patient.getName()
               << '|' << doctorId << '|' << (isUrgent ? 'U' : 'N') << '\n';
        current = current->next;
    }
}

void PatientQueue::clear() {
    PatientNode* current = front;
    while (current != nullptr) {
        PatientNode* nextNode = current->next;
        delete current;
        current = nextNode;
    }

    front = nullptr;
    rear = nullptr;
    count = 0;
}
