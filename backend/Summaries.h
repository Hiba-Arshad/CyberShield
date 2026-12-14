#ifndef SUMMARIES_H
#define SUMMARIES_H
#include "DeviceList.h"
#include "NetworkGraph.h"
#include "IncidentList.h"
#include "MonitoringList.h"
#include "AlertPriorityQueue.h"

struct Summary {
    int devices, connected, threats, isolated, critical, incoming, prioritized;
    int incidents, unresolved, resolved;
    std::string networkStatus;
};

Summary calculateSummary(DeviceList& devices, NetworkGraph& graph, AlertQueue& alerts,
                         AlertPriorityQueue& priority, IncidentList& incidents) {
    Summary summary = {};
    for (Node* temp = devices.first(); temp != nullptr; temp = temp->next) {
        summary.devices++;
        if (temp->device.status == "Infected") summary.threats++;
        if (temp->device.status == "Isolated") summary.isolated++;
    }
    summary.connected = graph.connectedCount(devices);
    summary.incoming = alerts.count();
    summary.prioritized = priority.count();
    summary.critical = alerts.count("CRITICAL") + priority.count("CRITICAL");
    for (IncidentNode* temp = incidents.first(); temp != nullptr; temp = temp->next) {
        summary.incidents++;
        if (temp->incident.status == "Resolved") summary.resolved++;
        else summary.unresolved++;
    }
    if (summary.devices == 0) summary.networkStatus = "NO DEVICES";
    else if (summary.threats > 0 || summary.critical > 0) summary.networkStatus = "AT RISK";
    else if (summary.isolated > 0 || summary.incoming + summary.prioritized > 0 || summary.unresolved > 0) summary.networkStatus = "ATTENTION";
    else summary.networkStatus = "NORMAL";
    return summary;
}

std::string dashboard(Summary& summary, IncidentList& incidents) {
    std::string result = "DASHBOARD|" + std::to_string(summary.devices) + "|" + std::to_string(summary.connected) +
        "|" + std::to_string(summary.threats) + "|" + std::to_string(summary.isolated) + "|" +
        std::to_string(summary.critical) + "|" + summary.networkStatus + "|RECENT";
    IncidentNode* temp = incidents.last();
    int shown = 0;
    while (temp != nullptr && shown < 5) {
        result += "|" + incidents.record(temp->incident);
        temp = temp->previous;
        shown++;
    }
    return result;
}

std::string reportRow(const std::string& section, const std::string& item, const std::string& value) {
    return "|" + section + "|" + item + "|" + value;
}

std::string reports(Summary& summary, DeviceList& devices, AlertQueue& alerts,
                    AlertPriorityQueue& priority, MonitoringList& monitoring, bool automated=false, bool running=false) {
    std::string result = "REPORTS";
    result += reportRow("Device summary", "Registered", std::to_string(summary.devices));
    result += reportRow("Device summary", "With an active neighbor", std::to_string(summary.connected));
    result += reportRow("Device summary", "Infected", std::to_string(summary.threats));
    result += reportRow("Device summary", "Isolated", std::to_string(summary.isolated));
    result += reportRow("Device summary", "Network status", summary.networkStatus);
    for (Node* temp = devices.first(); temp != nullptr; temp = temp->next)
        result += reportRow("Device details", std::to_string(temp->device.id) + " - " + temp->device.name, temp->device.ip + " / " + temp->device.type + " / " + temp->device.status);
    result += reportRow("Incident summary", "Total", std::to_string(summary.incidents));
    result += reportRow("Incident summary", "Unresolved", std::to_string(summary.unresolved));
    result += reportRow("Incident summary", "Resolved", std::to_string(summary.resolved));
    const std::string severities[4] = {"CRITICAL", "HIGH", "MEDIUM", "LOW"};
    for (int i = 0; i < 4; i++) {
        result += reportRow("Incoming alert severity", severities[i], std::to_string(alerts.count(severities[i])));
        result += reportRow("Priority alert severity", severities[i], std::to_string(priority.count(severities[i])));
        result += reportRow("All pending alert severity", severities[i], std::to_string(alerts.count(severities[i]) + priority.count(severities[i])));
    }
    if (summary.isolated == 0) result += reportRow("Isolated devices", "None", "0");
    for (Node* temp = devices.first(); temp != nullptr; temp = temp->next)
        if (temp->device.status == "Isolated") result += reportRow("Isolated devices", std::to_string(temp->device.id), temp->device.name);
    result += reportRow("Monitoring results", "Checks performed (Start and Next)", std::to_string(monitoring.checkCount()));
    int id = monitoring.currentId();
    result += reportRow("Monitoring results", "Cycle state", automated ? (running ? "RUNNING (continuous simulation)" : "PAUSED (continuous simulation)") : monitoring.empty() ? "EMPTY" : id == 0 ? "STOPPED" : "MANUAL CURSOR");
    Node* current = devices.search(id);
    result += reportRow("Monitoring results", "Current device", current == nullptr ? "None" : std::to_string(id) + " - " + current->device.name + " / " + current->device.status);
    return result;
}
#endif
