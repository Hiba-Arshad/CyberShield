#ifndef ALERT_PRIORITY_QUEUE_H
#define ALERT_PRIORITY_QUEUE_H
#include "AlertQueue.h"

struct PriorityNode {
    Alert alert;
    PriorityNode* next;
};
class AlertPriorityQueue {
    PriorityNode* front;
    int rank(const std::string& severity) {
        if (severity == "CRITICAL") return 4;
        if (severity == "HIGH") return 3;
        if (severity == "MEDIUM") return 2;
        return 1;
    }
public:
    AlertPriorityQueue() { front = nullptr; }
    int count(const std::string& severity = "") {
        int total = 0;
        PriorityNode* temp = front;
        while (temp != nullptr) {
            if (severity.empty() || temp->alert.severity == severity) total++;
            temp = temp->next;
        }
        return total;
    }
    ~AlertPriorityQueue() { Alert alert; while (remove(alert)) {} }
    void insert(const Alert& alert) {
        PriorityNode* newNode = new PriorityNode;
        newNode->alert = alert;
        // Walk past equal severities so ties preserve their incoming order.
        if (front == nullptr || rank(alert.severity) > rank(front->alert.severity)) {
            newNode->next = front;
            front = newNode;
        } else {
            PriorityNode* temp = front;
            while (temp->next != nullptr && rank(temp->next->alert.severity) >= rank(alert.severity))
                temp = temp->next;
            newNode->next = temp->next;
            temp->next = newNode;
        }
    }
    bool remove(Alert& alert) {
        if (front == nullptr) return false;
        PriorityNode* temp = front;
        alert = temp->alert;
        front = front->next;
        delete temp;
        return true;
    }
    bool removeById(int id, Alert& alert) {
        PriorityNode* temp = front;
        PriorityNode* previous = nullptr;
        while (temp != nullptr && temp->alert.id != id) { previous = temp; temp = temp->next; }
        if (temp == nullptr) return false;
        alert = temp->alert;
        if (previous == nullptr) front = temp->next;
        else previous->next = temp->next;
        delete temp;
        return true;
    }
    std::string display() {
        std::string result = "PRIORITY";
        PriorityNode* temp = front;
        while (temp != nullptr) {
            const Alert& a = temp->alert;
            result += "|" + std::to_string(a.id) + "|" + std::to_string(a.deviceId) + "|" + a.incidentType + "|" + a.severity + "|" + a.description;
            temp = temp->next;
        }
        return result;
    }
};
#endif
