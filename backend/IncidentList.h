#ifndef INCIDENT_LIST_H
#define INCIDENT_LIST_H
#include "AlertQueue.h"

struct Incident {
    int id, deviceId;
    std::string incidentType, severity, status, description;
};
struct IncidentNode {
    Incident incident;
    IncidentNode* next;
    IncidentNode* previous;
};
class IncidentList {
    IncidentNode* head;
    IncidentNode* tail;
    IncidentNode* current;
public:
    IncidentList() { head = nullptr; tail = nullptr; current = nullptr; }
    ~IncidentList() {
        while (head != nullptr) {
            IncidentNode* temp = head;
            head = head->next;
            delete temp;
        }
    }
    IncidentNode* first() { return head; }
    IncidentNode* last() { return tail; }
    bool insert(const Incident& incident) {
        if (search(incident.id) != nullptr) return false;
        IncidentNode* newNode = new IncidentNode;
        newNode->incident = incident;
        newNode->next = nullptr;
        newNode->previous = tail;
        if (tail == nullptr) head = newNode;
        else tail->next = newNode;
        tail = newNode;
        current = newNode;
        return true;
    }
    IncidentNode* search(int id) {
        IncidentNode* temp = head;
        while (temp != nullptr) {
            if (temp->incident.id == id) return temp;
            temp = temp->next;
        }
        return nullptr;
    }
    bool select(int id) {
        IncidentNode* temp = search(id);
        if (temp == nullptr) return false;
        current = temp;
        return true;
    }
    bool previous() {
        if (current == nullptr || current->previous == nullptr) return false;
        current = current->previous;
        return true;
    }
    bool next() {
        if (current == nullptr || current->next == nullptr) return false;
        current = current->next;
        return true;
    }
    std::string record(const Incident& incident) {
        return std::to_string(incident.id) + "|" + std::to_string(incident.deviceId) + "|" + incident.incidentType + "|" + incident.severity + "|" + incident.status + "|" + incident.description;
    }
    std::string currentRecord() {
        return current == nullptr ? "INCIDENT|EMPTY" : "INCIDENT|" + record(current->incident);
    }
    std::string display() {
        std::string result = "INCIDENTS";
        IncidentNode* temp = head;
        while (temp != nullptr) {
            result += "|" + record(temp->incident);
            temp = temp->next;
        }
        return result;
    }
};
#endif
