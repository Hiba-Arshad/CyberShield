#ifndef APPLICATION_H
#define APPLICATION_H
#include <iostream>
#include <string>
#include <climits>
#include "DeviceList.h"
#include "NetworkGraph.h"
#include "MonitoringList.h"
#include "AlertQueue.h"
#include "AlertPriorityQueue.h"
#include "IncidentList.h"
#include "ActionStack.h"
#include "Summaries.h"
#include "FullSimulation.h"
#include "ContinuousMonitoring.h"

inline bool readId(const std::string& text, int& id) {
    if (text.empty()) return false;
    id = 0;
    for (unsigned int i = 0; i < text.size(); i++) {
        if (text[i] < '0' || text[i] > '9') return false;
        int digit = text[i] - '0';
        if (id > (INT_MAX - digit) / 10) return false;
        id = id * 10 + digit;
    }
    return id > 0;
}
inline bool validText(const std::string& text) {
    if (text.empty() || text.size() > 100) return false;
    bool hasContent = false;
    for (unsigned int i = 0; i < text.size(); i++) {
        unsigned char character = text[i];
        if (character < 32 || character == 127) return false;
        if (character != ' ') hasContent = true;
    }
    return hasContent;
}
inline bool validIp(const std::string& ip) {
    int parts = 0, value = 0, digits = 0;
    for (unsigned int i = 0; i <= ip.size(); i++) {
        if (i == ip.size() || ip[i] == '.') {
            if (digits == 0 || value > 255) return false;
            parts++;
            value = 0;
            digits = 0;
        } else {
            if (ip[i] < '0' || ip[i] > '9' || digits == 3) return false;
            value = value * 10 + ip[i] - '0';
            digits++;
        }
    }
    return parts == 4;
}

// One application owns the existing manual structures. Both frontends call this
// same dispatcher; the native GUI calls it directly inside the C++ process.
class Application {
public:
    DeviceList devices;
    NetworkGraph graph;
    MonitoringList monitoring;
    AlertQueue alerts;
    AlertPriorityQueue priority;
    IncidentList incidents;
    ActionStack actions;
    FullSimulation simulation;
    ContinuousMonitoring automatic;
    int lastAlertId;
    int lastIncidentId;
    Application() { lastAlertId = 0; lastIncidentId = 0; }
    std::string execute(const std::string& line) {
        // Fixed protocol fields; device storage is exclusively the linked list.
        std::string fields[6];
        int count = 0;
        std::string field;
        bool validFormat = !line.empty() && line.back() == '|';
        for (unsigned int i = 0; i < line.size(); i++) {
            if (line[i] == '|') {
                if (count == 6) { validFormat = false; break; }
                fields[count++] = field;
                field.clear();
            } else field += line[i];
        }
        std::string command = fields[0], response;
        int id = 0;
        if (!validFormat || count == 0) response = "ERROR|Invalid command format.";
        else if (command == "AUTO_START" && count == 1) response = simulation.locked() ? "ERROR|Reset the full demonstration before starting continuous monitoring." : automatic.start(devices, graph, monitoring);
        else if (command == "AUTO_PAUSE" && count == 1) response = automatic.pause();
        else if (command == "AUTO_STOP" && count == 1) response = automatic.stop(devices, alerts, priority, incidents, actions);
        else if (command == "AUTO_STATUS" && count == 1) response = automatic.status();
        else if (command == "AUTO_EVENTS" && count == 1) response = automatic.events();
        else if (command == "AUTO_TICK" && count == 1) response = automatic.tick(devices, graph, monitoring, alerts, priority, incidents, actions, lastAlertId, lastIncidentId);
        else if (automatic.locked() && command.compare(0,4,"SIM_")==0) response = "ERROR|Stop continuous monitoring before using the full demonstration.";
        else if (command == "SIM_START" && count == 1) response = simulation.start(devices, graph, lastAlertId, lastIncidentId);
        else if (command == "SIM_PAUSE" && count == 1) response = simulation.pause();
        else if (command == "SIM_RESET" && count == 1) response = simulation.reset(devices, alerts, priority, incidents, actions);
        else if (command == "SIM_STATUS" && count == 1) response = simulation.status();
        else if (command == "SIM_STEP" && count == 1) response = simulation.step(devices, graph, alerts, priority, incidents, actions, lastAlertId, lastIncidentId);
        else if ((simulation.locked() || automatic.locked()) && command != "PING" && command != "HELP" && command != "EXIT" &&
                 command != "LIST_DEVICES" && command != "SEARCH_DEVICE" && command != "DEVICE_EXISTS" &&
                 command != "GET_NETWORK" && command != "LIST_CONNECTIONS" && command != "CHECK_CONNECTION" && command != "CONNECTED_DEVICES" &&
                 command != "CURRENT_MONITOR" && command != "LIST_ALERTS" && command != "LIST_PRIORITY" && command != "LIST_INCIDENTS" &&
                 command != "CURRENT_INCIDENT" && command != "LIST_ACTIONS" && command != "GET_DASHBOARD" && command != "GET_REPORTS")
            response = "ERROR|Automated response owns the current run. Stop continuous monitoring or reset the full demonstration before editing.";
        else if (command == "PING" && count == 1) response = "OK|PONG";
        else if (command == "HELP" && count == 1)
            response = "OK|Commands: PING, HELP, EXIT, ADD_DEVICE, DELETE_DEVICE, SEARCH_DEVICE, UPDATE_DEVICE, LIST_DEVICES, DEVICE_EXISTS, ADD_CONNECTION, REMOVE_CONNECTION, CHECK_CONNECTION, LIST_CONNECTIONS, CONNECTED_DEVICES, PROPAGATE_THREAT, GET_NETWORK, START_MONITORING, NEXT_DEVICE, CURRENT_MONITOR, GENERATE_ALERT, DEQUEUE_ALERT, LIST_ALERTS, PRIORITIZE_ALERTS, LIST_PRIORITY, INVESTIGATE_ALERT, LIST_INCIDENTS, CURRENT_INCIDENT, PREVIOUS_INCIDENT, NEXT_INCIDENT, SEARCH_INCIDENT, SET_INCIDENT_STATUS, LIST_ACTIONS, POP_ACTION, UNDO_ACTION, ISOLATE_DEVICE, RECOVER_DEVICE, GET_DASHBOARD, GET_REPORTS, SIM_START, SIM_STEP, SIM_PAUSE, SIM_RESET, SIM_STATUS, AUTO_START, AUTO_TICK, AUTO_PAUSE, AUTO_STOP, AUTO_STATUS, AUTO_EVENTS";
        else if (command == "EXIT" && count == 1) {
            return "OK|BYE";
        } else if ((command == "ADD_DEVICE" || command == "UPDATE_DEVICE") && count == 6) {
            if (!readId(fields[1], id)) response = "ERROR|Device ID must be a positive integer (maximum 2147483647).";
            else if (!validText(fields[2]) || !validText(fields[4]) || !validText(fields[5]))
                response = "ERROR|Name, type and status must contain 1-100 bytes without control characters.";
            else if (!validIp(fields[3])) response = "ERROR|Enter a valid IPv4 address.";
            else {
                Device device;
                device.id = id;
                device.name = fields[2];
                device.ip = fields[3];
                device.type = fields[4];
                device.status = fields[5];
                // These reserved states drive the simulation; normalize their spelling.
                std::string state = device.status;
                for (unsigned int i = 0; i < state.size(); i++)
                    if (state[i] >= 'A' && state[i] <= 'Z') state[i] += 'a' - 'A';
                if (state == "isolated") device.status = "Isolated";
                if (state == "infected") device.status = "Infected";
                if (command == "ADD_DEVICE") {
                    if (devices.exists(id)) response = "ERROR|Device ID already exists.";
                    else if (!graph.addDevice(id)) response = "ERROR|Network limit reached (50 devices).";
                    else if (!devices.add(device)) { graph.removeDevice(id); response = "ERROR|Device insertion failed."; }
                    else { monitoring.add(id); response = "OK|Device added."; }
                }
                else response = devices.update(device) ? "OK|Device updated." : "ERROR|Device not found.";
            }
        } else if ((command == "DELETE_DEVICE" || command == "SEARCH_DEVICE" || command == "DEVICE_EXISTS") && count == 2) {
            if (!readId(fields[1], id)) response = "ERROR|Device ID must be a positive integer (maximum 2147483647).";
            else if (command == "DELETE_DEVICE") {
                if (devices.remove(id)) { graph.removeDevice(id); monitoring.remove(id); response = "OK|Device deleted."; }
                else response = "ERROR|Device not found.";
            }
            else if (command == "DEVICE_EXISTS") response = devices.exists(id) ? "OK|YES" : "OK|NO";
            else {
                Node* temp = devices.search(id);
                response = temp == nullptr ? "ERROR|Device not found." : "OK|DEVICES|" + devices.record(temp->device);
            }
        } else if (command == "LIST_DEVICES" && count == 1) {
            std::string records = devices.display();
            response = "OK|DEVICES";
            if (!records.empty()) response += "|" + records;
        } else if ((command == "ADD_CONNECTION" || command == "REMOVE_CONNECTION" || command == "CHECK_CONNECTION") && count == 3) {
            int second = 0;
            if (!readId(fields[1], id) || !readId(fields[2], second)) response = "ERROR|Device IDs must be positive integers.";
            else response = graph.connection(devices, command, id, second);
        } else if ((command == "CONNECTED_DEVICES" || command == "PROPAGATE_THREAT") && count == 2) {
            if (!readId(fields[1], id)) response = "ERROR|Device ID must be a positive integer.";
            else if (command == "CONNECTED_DEVICES") response = graph.neighbors(devices, id);
            else response = graph.propagate(devices, id);
        } else if (command == "LIST_CONNECTIONS" && count == 1) response = graph.connections(devices);
        else if (command == "GET_NETWORK" && count == 1) response = graph.snapshot(devices);
        else if ((command == "START_MONITORING" || command == "NEXT_DEVICE" || command == "CURRENT_MONITOR") && count == 1) {
            if (command == "START_MONITORING") monitoring.start();
            if (command == "NEXT_DEVICE") monitoring.next();
            int currentId = monitoring.currentId();
            if (currentId != 0) response = "OK|MONITOR|" + devices.record(devices.search(currentId)->device);
            else if (command == "NEXT_DEVICE") response = monitoring.empty() ? "ERROR|No devices to monitor." : "ERROR|Start monitoring first.";
            else response = monitoring.empty() ? "OK|MONITOR|EMPTY" : "OK|MONITOR|STOPPED";
        } else if (command == "GENERATE_ALERT" && count == 5) {
            std::string severity = fields[3];
            for (unsigned int i = 0; i < severity.size(); i++)
                if (severity[i] >= 'a' && severity[i] <= 'z') severity[i] -= 'a' - 'A';
            if (!readId(fields[1], id)) response = "ERROR|Device ID must be a positive integer.";
            else if (!devices.exists(id)) response = "ERROR|Device not found.";
            else if (!validText(fields[2]) || !validText(fields[4])) response = "ERROR|Incident type and description must contain 1-100 bytes without control characters.";
            else if (severity != "LOW" && severity != "MEDIUM" && severity != "HIGH" && severity != "CRITICAL") response = "ERROR|Severity must be LOW, MEDIUM, HIGH or CRITICAL.";
            else if (lastAlertId == INT_MAX) response = "ERROR|Alert ID limit reached.";
            else {
                Alert alert;
                alert.id = ++lastAlertId;
                alert.deviceId = id;
                alert.incidentType = fields[2];
                alert.severity = severity;
                alert.description = fields[4];
                alerts.enqueue(alert);
                response = "OK|Alert generated: " + std::to_string(alert.id);
            }
        } else if (command == "DEQUEUE_ALERT" && count == 1) {
            Alert removed;
            response = alerts.dequeue(removed) ? "OK|DEQUEUED|" + alerts.record(removed) : "ERROR|Alert queue is empty.";
        } else if (command == "LIST_ALERTS" && count == 1) response = "OK|" + alerts.display();
        else if (command == "PRIORITIZE_ALERTS" && count == 1) {
            Alert alert;
            int moved = 0;
            while (alerts.dequeue(alert)) { priority.insert(alert); moved++; }
            response = "OK|Alerts moved to priority queue: " + std::to_string(moved);
        } else if (command == "LIST_PRIORITY" && count == 1) response = "OK|" + priority.display();
        else if (command == "INVESTIGATE_ALERT" && count == 1) {
            Alert alert;
            if (lastIncidentId == INT_MAX) response = "ERROR|Incident ID limit reached.";
            else if (!priority.remove(alert)) response = "ERROR|Priority queue is empty. Prioritize incoming alerts first.";
            else {
                Incident incident;
                incident.id = ++lastIncidentId;
                incident.deviceId = alert.deviceId;
                incident.incidentType = alert.incidentType;
                incident.severity = alert.severity;
                incident.status = "Investigating";
                incident.description = alert.description;
                incidents.insert(incident);
                InvestigationAction action;
                action.incidentId = incident.id;
                action.description = "Investigated alert " + std::to_string(alert.id);
                action.oldStatus = "None";
                action.newStatus = incident.status;
                action.undoable = false; // Creating an incident is permanent within this session.
                actions.push(action);
                response = "OK|" + incidents.currentRecord();
            }
        } else if (command == "LIST_INCIDENTS" && count == 1) response = "OK|" + incidents.display();
        else if (command == "CURRENT_INCIDENT" && count == 1) response = "OK|" + incidents.currentRecord();
        else if ((command == "PREVIOUS_INCIDENT" || command == "NEXT_INCIDENT") && count == 1) {
            bool moved = command == "PREVIOUS_INCIDENT" ? incidents.previous() : incidents.next();
            response = moved ? "OK|" + incidents.currentRecord() : "ERROR|No incident in that direction.";
        } else if (command == "SEARCH_INCIDENT" && count == 2) {
            if (!readId(fields[1], id)) response = "ERROR|Incident ID must be a positive integer.";
            else response = incidents.select(id) ? "OK|" + incidents.currentRecord() : "ERROR|Incident not found.";
        } else if (command == "SET_INCIDENT_STATUS" && count == 3) {
            if (!readId(fields[1], id)) response = "ERROR|Incident ID must be a positive integer.";
            else if (fields[2] != "Open" && fields[2] != "Investigating" && fields[2] != "Resolved") response = "ERROR|Status must be Open, Investigating or Resolved.";
            else {
                IncidentNode* node = incidents.search(id);
                if (node == nullptr) response = "ERROR|Incident not found.";
                else if (node->incident.status == fields[2]) response = "ERROR|Incident already has that status.";
                else {
                    InvestigationAction action;
                    action.incidentId = id;
                    action.description = "Changed investigation status";
                    action.oldStatus = node->incident.status;
                    action.newStatus = fields[2];
                    action.undoable = true;
                    actions.push(action);
                    node->incident.status = fields[2];
                    incidents.select(id);
                    response = "OK|" + incidents.currentRecord();
                }
            }
        } else if (command == "LIST_ACTIONS" && count == 1) response = "OK|" + actions.display();
        else if (command == "POP_ACTION" && count == 1) {
            InvestigationAction action;
            response = actions.pop(action) ? "OK|POPPED|" + actions.record(action) : "ERROR|Action stack is empty.";
        } else if (command == "UNDO_ACTION" && count == 1) {
            InvestigationAction action;
            if (!actions.peek(action)) response = "ERROR|Action stack is empty.";
            else if (!action.undoable) response = "ERROR|Incident creation cannot be undone. Pop the log entry to reach earlier actions.";
            else {
                IncidentNode* node = incidents.search(action.incidentId);
                if (node == nullptr || node->incident.status != action.newStatus)
                    response = "ERROR|Cannot undo: incident status no longer matches this action.";
                else {
                    node->incident.status = action.oldStatus;
                    actions.pop(action);
                    incidents.select(action.incidentId);
                    response = "OK|Undid status change for incident " + std::to_string(action.incidentId);
                }
            }
        } else if ((command == "ISOLATE_DEVICE" || command == "RECOVER_DEVICE") && count == 2) {
            if (!readId(fields[1], id)) response = "ERROR|Device ID must be a positive integer.";
            else {
                Node* node = devices.search(id);
                if (node == nullptr) response = "ERROR|Device not found.";
                else {
                    node->device.status = command == "ISOLATE_DEVICE" ? "Isolated" : "Healthy";
                    response = command == "ISOLATE_DEVICE" ? "OK|Device isolated; configured connections blocked." : "OK|Device recovered to Healthy; configured connections re-enabled where possible.";
                }
            }
        } else if ((command == "GET_DASHBOARD" || command == "GET_REPORTS") && count == 1) {
            Summary summary = calculateSummary(devices, graph, alerts, priority, incidents);
            response = "OK|" + (command == "GET_DASHBOARD" ? dashboard(summary, incidents) : reports(summary, devices, alerts, priority, monitoring, automatic.locked(), automatic.running()));
            if(command=="GET_REPORTS") {
                response+=reportRow("Continuous simulation","State",automatic.running() ? "RUNNING" : automatic.locked() ? "PAUSED" : "STOPPED");
                response+=reportRow("Continuous simulation","Latest activity",automatic.lastMessage());
                response+=reportRow("Continuous simulation","Timer ticks",std::to_string(automatic.tickCount()));
                response+=reportRow("Continuous simulation","Automatically resolved incidents",std::to_string(automatic.resolvedCount()));
            }
        }
        else response = "ERROR|Invalid command or number of fields. Use HELP|.";

        return response;
    }
};
#endif

