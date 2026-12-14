#ifndef MONITORING_LIST_H
#define MONITORING_LIST_H

struct MonitoringNode {
    int deviceId;
    MonitoringNode* next;
};

class MonitoringList {
    MonitoringNode* head;
    MonitoringNode* current;
    unsigned long long checks;
public:
    MonitoringList() { head = nullptr; current = nullptr; checks = 0; }
    ~MonitoringList() {
        while (head != nullptr) remove(head->deviceId);
    }

    void add(int id) {
        MonitoringNode* temp = head;
        if (head != nullptr) {
            do {
                if (temp->deviceId == id) return;
                temp = temp->next;
            } while (temp != head);
        }
        MonitoringNode* newNode = new MonitoringNode;
        newNode->deviceId = id;
        if (head == nullptr) {
            head = newNode;
            newNode->next = head;
        } else {
            temp = head;
            while (temp->next != head) temp = temp->next;
            temp->next = newNode;
            newNode->next = head;
        }
    }

    void remove(int id) {
        if (head == nullptr) return;
        MonitoringNode* previous = head;
        while (previous->next != head) previous = previous->next;
        MonitoringNode* temp = head;
        do {
            if (temp->deviceId == id) {
                if (temp->next == temp) { head = nullptr; current = nullptr; }
                else {
                    previous->next = temp->next;
                    if (temp == head) head = temp->next;
                    if (temp == current) current = temp->next;
                }
                delete temp;
                return;
            }
            previous = temp;
            temp = temp->next;
        } while (temp != head);
    }

    unsigned long long checkCount() { return checks; }
    int start() { current = head; if (current != nullptr) checks++; return currentId(); }
    int next() {
        if (current != nullptr) { current = current->next; checks++; }
        return currentId();
    }
    int currentId() { return current == nullptr ? 0 : current->deviceId; }
    bool empty() { return head == nullptr; }
};
#endif
