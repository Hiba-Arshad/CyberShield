#ifndef ALERT_QUEUE_H
#define ALERT_QUEUE_H
#include <string>

struct Alert {
    int id;
    int deviceId;
    std::string incidentType, severity, description;
};
struct AlertNode {
    Alert alert;
    AlertNode* next;
};
class AlertQueue {
    AlertNode* front;
    AlertNode* rear;
public:
    AlertQueue() { front = nullptr; rear = nullptr; }
    int count(const std::string& severity = "") {
        int total = 0;
        AlertNode* temp = front;
        while (temp != nullptr) {
            if (severity.empty() || temp->alert.severity == severity) total++;
            temp = temp->next;
        }
        return total;
    }
    ~AlertQueue() {
        Alert removed;
        while (dequeue(removed)) {}
    }
    void enqueue(const Alert& alert) {
        AlertNode* newNode = new AlertNode;
        newNode->alert = alert;
        newNode->next = nullptr;
        if (rear == nullptr) front = newNode;
        else rear->next = newNode;
        rear = newNode;
    }
    bool dequeue(Alert& removed) {
        if (front == nullptr) return false;
        AlertNode* temp = front;
        removed = temp->alert;
        front = front->next;
        if (front == nullptr) rear = nullptr;
        delete temp;
        return true;
    }
    bool removeById(int id, Alert& removed) {
        AlertNode* temp = front;
        AlertNode* previous = nullptr;
        while (temp != nullptr && temp->alert.id != id) { previous = temp; temp = temp->next; }
        if (temp == nullptr) return false;
        removed = temp->alert;
        if (previous == nullptr) front = temp->next;
        else previous->next = temp->next;
        if (temp == rear) rear = previous;
        delete temp;
        return true;
    }
    std::string record(const Alert& alert) {
        return std::to_string(alert.id) + "|" + std::to_string(alert.deviceId) + "|" +
               alert.incidentType + "|" + alert.severity + "|" + alert.description;
    }
    std::string display() {
        std::string result = "ALERTS";
        AlertNode* temp = front;
        while (temp != nullptr) {
            result += "|" + record(temp->alert);
            temp = temp->next;
        }
        return result;
    }
};
#endif
