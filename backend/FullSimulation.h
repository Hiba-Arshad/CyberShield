#ifndef FULL_SIMULATION_H
#define FULL_SIMULATION_H
#include "NetworkGraph.h"
#include "AlertPriorityQueue.h"
#include "IncidentList.h"
#include "ActionStack.h"

// One backend-owned demonstration. The GUI only requests its next visible step.
class FullSimulation {
    int stage, failedLogins, targetId, alertId, incidentId;
    bool active, paused;
    std::string explanation;

    void record(ActionStack& actions, const std::string& text) {
        InvestigationAction action;
        action.incidentId = incidentId;
        action.description = text;
        action.oldStatus = "None";
        action.newStatus = "None";
        action.undoable = false;
        actions.push(action);
    }

public:
    FullSimulation() {
        stage = failedLogins = targetId = alertId = incidentId = 0;
        active = paused = false;
        explanation = "Ready. Requires a Healthy network with an existing connection.";
    }
    bool locked() { return active; }
    std::string status() {
        std::string state = active ? (paused ? "PAUSED" : "RUNNING") : stage == 12 ? "COMPLETE" : "READY";
        return "OK|SIMULATION|" + state + "|" + std::to_string(stage) + "|" +
            std::to_string(targetId) + "|" + std::to_string(failedLogins) + "|3|" + explanation;
    }
    std::string start(DeviceList& devices, NetworkGraph& graph, int lastAlertId, int lastIncidentId) {
        if (active) {
            paused = false;
            return status(); // Start resumes; it never creates a second run.
        }
        if (lastAlertId == 2147483647 || lastIncidentId == 2147483647)
            return "ERROR|Cannot start: alert/incident capacity is exhausted.";
        int candidate = 0;
        for (Node* temp = devices.first(); temp != nullptr; temp = temp->next) {
            if (temp->device.status != "Healthy")
                return "ERROR|Recover all devices to Healthy before starting the full simulation.";
            if (graph.hasConnection(temp->device.id)) candidate = temp->device.id;
        }
        if (candidate == 0) return "ERROR|Register at least two Healthy devices and connect them first.";
        stage = 1;
        failedLogins = alertId = incidentId = 0;
        targetId = candidate;
        active = true;
        paused = false;
        explanation = "Healthy baseline: existing registered devices and configured connections are unchanged.";
        return status();
    }
    std::string pause() {
        if (!active) return "ERROR|No simulation is running.";
        paused = true;
        return status();
    }
    std::string step(DeviceList& devices, NetworkGraph& graph, AlertQueue& incoming,
                     AlertPriorityQueue& priority, IncidentList& incidents, ActionStack& actions,
                     int& lastAlertId, int& lastIncidentId) {
        if (!active || paused) return "ERROR|Start or resume the simulation before advancing.";
        if (stage == 1) {
            stage = 2;
            explanation = "C++ selected registered device " + std::to_string(targetId) + " as the simulated attack target.";
        } else if (stage == 2 || stage == 3) {
            stage = 3;
            failedLogins++;
            explanation = "Simulated failed login " + std::to_string(failedLogins) + " of 3. No real login request was sent.";
            if (failedLogins >= 3) {
                stage = 4;
                explanation = "Brute-force attack detected: 3 failed logins reached the C++ threshold of 3.";
            }
        } else if (stage == 4) {
            stage = 5;
            alertId = ++lastAlertId;
            explanation = "Alert " + std::to_string(alertId) + " assigned CRITICAL severity by the simulated brute-force detection rule.";
        } else if (stage == 5) {
            stage = 6;
            Alert alert;
            alert.id = alertId;
            alert.deviceId = targetId;
            alert.incidentType = "Simulated brute-force attack";
            alert.severity = "CRITICAL";
            alert.description = "Three simulated failed logins exceeded the detection threshold.";
            incoming.enqueue(alert);
            explanation = "Detected alert entered the actual incoming FIFO queue.";
        } else if (stage == 6) {
            // Preserve other incoming alerts and their FIFO order.
            Alert alert;
            if (!incoming.removeById(alertId, alert)) return "ERROR|Simulation alert is missing from the incoming queue.";
            priority.insert(alert);
            stage = 7;
            devices.search(targetId)->device.status = "Infected";
            explanation = "Demo alert moved into the actual severity priority queue; target marked Infected (red).";
        } else if (stage == 7) {
            stage = 8;
            graph.propagate(devices, targetId);
            explanation = "C++ traversed the target's graph neighbors and simulated one-hop infection.";
        } else if (stage == 8) {
            stage = 9;
            // Contain every device infected by this demo, including neighbors.
            for (Node* temp = devices.first(); temp != nullptr; temp = temp->next)
                if (temp->device.status == "Infected") temp->device.status = "Isolated";
            explanation = "Target and propagated infections isolated (gray); their configured connections are preserved but blocked.";
        } else if (stage == 9) {
            Alert alert;
            if (!priority.removeById(alertId, alert)) return "ERROR|Simulation alert is missing from the priority queue.";
            Incident incident;
            incident.id = ++lastIncidentId;
            incident.deviceId = targetId;
            incident.incidentType = alert.incidentType;
            incident.severity = alert.severity;
            incident.status = "Investigating";
            incident.description = alert.description;
            incidents.insert(incident);
            incidentId = incident.id;
            record(actions, "Demo: detected 3 failed logins and prioritized alert " + std::to_string(alertId));
            record(actions, "Demo: simulated infection and one-hop propagation");
            record(actions, "Demo: isolated target and infected neighbors; connections blocked");
            stage = 10;
            explanation = "Incident " + std::to_string(incidentId) + " added to doubly linked history; response actions pushed to the stack.";
        } else if (stage == 10) {
            for (Node* temp = devices.first(); temp != nullptr; temp = temp->next)
                if (temp->device.status == "Isolated") temp->device.status = "Healthy";
            record(actions, "Demo: recovered affected devices to Healthy; connections restored");
            stage = 11;
            explanation = "Affected devices recovered to Healthy (green). Original configured connections are active again.";
        } else if (stage == 11) {
            incidents.search(incidentId)->incident.status = "Resolved";
            record(actions, "Demo: resolved incident after verified containment and recovery");
            stage = 12;
            active = false;
            explanation = "Threat Detected, Contained and Resolved Successfully.";
        }
        return status();
    }
    std::string reset(DeviceList& devices, AlertQueue& incoming, AlertPriorityQueue& priority,
                      IncidentList& incidents, ActionStack& actions) {
        // While active, other mutations are blocked and baseline was all Healthy.
        if (active) {
            for (Node* temp = devices.first(); temp != nullptr; temp = temp->next)
                if (temp->device.status == "Infected" || temp->device.status == "Isolated") temp->device.status = "Healthy";
            Alert removed;
            incoming.removeById(alertId, removed);
            priority.removeById(alertId, removed);
            if (incidentId != 0) {
                IncidentNode* node = incidents.search(incidentId);
                node->incident.status = "Resolved";
                node->incident.description += " Demonstration reset; affected devices restored to baseline.";
                record(actions, "Demo: reset run; restored baseline and closed demonstration incident");
            }
        }
        active = paused = false;
        stage = failedLogins = targetId = alertId = incidentId = 0;
        explanation = "Simulation reset. Existing devices, connections and unrelated alerts/history preserved.";
        return status();
    }
};
#endif
