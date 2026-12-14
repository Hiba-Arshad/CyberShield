#ifndef DEVICE_LIST_H
#define DEVICE_LIST_H
#include <string>
struct Device {
    int id;
    std::string name, ip, type, status;
};
struct Node {
    Device device;
    Node* next;
};
class DeviceList {
    // The head holds the address of the first node, or nullptr for an empty list.
    Node* head;
public:
    DeviceList() { head = nullptr; }
    ~DeviceList() {
        while (head != nullptr) {
            Node* temp = head;
            head = head->next;
            delete temp;
        }
    }
    Node* search(int id) {
        Node* temp = head;
        while (temp != nullptr) {
            if (temp->device.id == id) return temp;
            temp = temp->next;
        }
        return nullptr;
    }
    Node* first() { return head; }
    bool exists(int id) { return search(id) != nullptr; }
    bool add(const Device& device) {
        if (exists(device.id)) return false;
        Node* newNode = new Node;
        newNode->device = device;
        newNode->next = head; // Link to the old first node before moving head.
        head = newNode;
        return true;
    }
    bool remove(int id) {
        Node* temp = head;
        Node* previous = nullptr;
        while (temp != nullptr && temp->device.id != id) {
            previous = temp;
            temp = temp->next;
        }
        if (temp == nullptr) return false;
        // Head deletion is separate; the same relinking also handles the tail.
        if (previous == nullptr) head = temp->next;
        else previous->next = temp->next;
        delete temp;
        return true;
    }
    bool update(const Device& device) {
        Node* temp = search(device.id);
        if (temp == nullptr) return false;
        temp->device = device;
        return true;
    }
    std::string record(const Device& device) {
        return std::to_string(device.id) + "|" + device.name + "|" + device.ip + "|" + device.type + "|" + device.status;
    }
    std::string display() {
        std::string result;
        Node* temp = head;
        while (temp != nullptr) {
            if (!result.empty()) result += "|";
            result += record(temp->device);
            temp = temp->next;
        }
        return result;
    }
};
#endif
