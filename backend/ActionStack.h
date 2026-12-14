#ifndef ACTION_STACK_H
#define ACTION_STACK_H
#include <string>

struct InvestigationAction {
    int incidentId;
    std::string description, oldStatus, newStatus;
    bool undoable;
};
struct ActionNode {
    InvestigationAction action;
    ActionNode* next;
};
class ActionStack {
    ActionNode* top;
public:
    ActionStack() { top = nullptr; }
    ~ActionStack() { InvestigationAction action; while (pop(action)) {} }
    void push(const InvestigationAction& action) {
        ActionNode* newNode = new ActionNode;
        newNode->action = action;
        newNode->next = top;
        top = newNode;
    }
    bool peek(InvestigationAction& action) {
        if (top == nullptr) return false;
        action = top->action;
        return true;
    }
    bool pop(InvestigationAction& action) {
        if (top == nullptr) return false;
        ActionNode* temp = top;
        action = temp->action;
        top = top->next;
        delete temp;
        return true;
    }
    std::string record(const InvestigationAction& action) {
        return std::to_string(action.incidentId) + "|" + action.description + "|" + action.oldStatus + "|" + action.newStatus + (action.undoable ? "|YES" : "|NO");
    }
    std::string display() {
        std::string result = "ACTIONS";
        ActionNode* temp = top;
        while (temp != nullptr) {
            result += "|" + record(temp->action);
            temp = temp->next;
        }
        return result;
    }
};
#endif
