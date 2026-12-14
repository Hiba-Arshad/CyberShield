#ifndef CONTINUOUS_MONITORING_H
#define CONTINUOUS_MONITORING_H
#include <climits>
#include "MonitoringList.h"
#include "NetworkGraph.h"
#include "AlertPriorityQueue.h"
#include "IncidentList.h"
#include "ActionStack.h"

// A repeatable simulated event source and response controller. The GUI provides
// timer ticks only; it never selects threats, severity or device state changes.
class ContinuousMonitoring {
    bool active, paused;
    int phase, target, signals, scenario, idleChecks, ownedAlert, currentIncident;
    int affected[50], affectedCount;
    unsigned long long ticks, completed;
    struct Activity { unsigned long long tick; int deviceId; std::string message; };
    Activity activity[30];
    int activityCount;
    std::string explanation;

    void log(int deviceId, const std::string& message) {
        if (activityCount == 30) {
            for (int i=1;i<30;i++) activity[i-1]=activity[i];
            activityCount--;
        }
        activity[activityCount].tick=ticks;
        activity[activityCount].deviceId=deviceId;
        activity[activityCount++].message=message;
        explanation=message;
    }
    void record(ActionStack& actions, const std::string& message) {
        InvestigationAction action;
        action.incidentId=currentIncident;
        action.description="Auto: "+message;
        action.oldStatus="None";
        action.newStatus="None";
        action.undoable=false;
        actions.push(action);
    }
public:
    ContinuousMonitoring() {
        active=paused=false;
        phase=target=signals=scenario=idleChecks=ownedAlert=currentIncident=affectedCount=activityCount=0;
        ticks=completed=0;
        explanation="Continuous simulation stopped. Register and connect Healthy devices, then Start Monitoring.";
    }
    bool locked() { return active; }
    bool running() { return active && !paused; }
    unsigned long long resolvedCount() { return completed; }
    unsigned long long tickCount() { return ticks; }
    std::string lastMessage() { return explanation; }
    std::string status() {
        return std::string("OK|AUTOMONITOR|")+(active ? (paused ? "PAUSED" : "RUNNING") : "STOPPED")+
            "|"+std::to_string(phase)+"|"+std::to_string(ticks)+"|"+std::to_string(target)+
            "|"+std::to_string(completed)+"|"+explanation;
    }
    std::string events() {
        std::string result="OK|ACTIVITY";
        for(int i=activityCount-1;i>=0;i--)
            result+="|"+std::to_string(activity[i].tick)+"|"+std::to_string(activity[i].deviceId)+"|"+activity[i].message;
        return result;
    }
    std::string start(DeviceList& devices, NetworkGraph& graph, MonitoringList& monitoring) {
        if(active) { paused=false; log(target,"Continuous monitoring resumed."); return status(); }
        bool connected=false;
        for(Node* node=devices.first();node!=nullptr;node=node->next) {
            if(node->device.status!="Healthy") return "ERROR|Recover all registered devices to Healthy before automated monitoring.";
            if(graph.hasConnection(node->device.id)) connected=true;
        }
        if(!connected) return "ERROR|Register at least two Healthy devices and connect them before Start Monitoring.";
        active=true; paused=false;
        phase=target=signals=idleChecks=ownedAlert=currentIncident=affectedCount=activityCount=0;
        ticks=completed=0;
        monitoring.start();
        log(monitoring.currentId(),"Continuous simulated monitoring started. Normal activity and supported threat events will be generated automatically.");
        return status();
    }
    std::string pause() {
        if(!active) return "ERROR|Continuous monitoring is not active.";
        paused=true; log(target,"Monitoring paused; event generation and response are frozen. Start Monitoring resumes.");
        return status();
    }
    std::string stop(DeviceList& devices, AlertQueue& incoming, AlertPriorityQueue& priority,
                     IncidentList& incidents, ActionStack& actions) {
        if(active) {
            // Start required a Healthy baseline and manual mutations stayed locked.
            for(Node* node=devices.first();node!=nullptr;node=node->next)
                if(node->device.status=="Infected" || node->device.status=="Isolated") node->device.status="Healthy";
            Alert removed;
            if(ownedAlert!=0) { incoming.removeById(ownedAlert,removed); priority.removeById(ownedAlert,removed); }
            if(currentIncident!=0) {
                IncidentNode* node=incidents.search(currentIncident);
                node->incident.status="Resolved";
                node->incident.description+=" Monitoring stopped; simulated device states restored to baseline.";
                record(actions,"monitoring stopped; baseline restored and partial incident closed");
            }
            active=paused=false;
            phase=target=signals=ownedAlert=currentIncident=affectedCount=0;
            log(0,"Monitoring stopped. Simulated device states restored; configured edges and unrelated pending alerts/history preserved.");
        }
        return status();
    }
    std::string tick(DeviceList& devices, NetworkGraph& graph, MonitoringList& monitoring,
                     AlertQueue& incoming, AlertPriorityQueue& priority, IncidentList& incidents,
                     ActionStack& actions, int& lastAlertId, int& lastIncidentId) {
        if(!running()) return "ERROR|Start or resume continuous monitoring before requesting a tick.";
        ticks++;
        int checked=monitoring.currentId();
        monitoring.next(); // Every tick advances the real circular list, even during response.
        if(phase==0) {
            if(incoming.count()>0 || priority.count()>0) {
                phase=2; log(checked,"Pending security alerts found; starting automatic severity prioritization.");
            } else if(++idleChecks<=2) {
                log(checked,"Normal simulated traffic and successful logins on device "+std::to_string(checked)+". No detection rule triggered.");
            } else {
                target=checked; signals=0; scenario=static_cast<int>(completed%2); phase=1;
                log(target,scenario==0 ? "Simulated login failures beginning; detector will require 3 failed attempts." :
                                        "Simulated suspicious-file events beginning; detector will require 2 matching events.");
            }
        } else if(phase==1) {
            signals++;
            int threshold=scenario==0 ? 3 : 2;
            if(signals<threshold) {
                log(target,"Observed "+std::to_string(signals)+" / "+std::to_string(threshold)+
                    (scenario==0 ? " simulated failed logins. Below brute-force threshold." : " simulated suspicious-file events. Below detection threshold."));
            } else {
                if(lastAlertId==INT_MAX) { paused=true; return "ERROR|Alert ID limit reached. Stop automated monitoring."; }
                Alert alert;
                alert.id=++lastAlertId; alert.deviceId=target;
                alert.incidentType=scenario==0 ? "Simulated brute-force attack" : "Simulated malware activity";
                alert.severity=scenario==0 ? "CRITICAL" : "HIGH";
                alert.description=std::to_string(threshold)+" simulated matching events reached the detection threshold.";
                incoming.enqueue(alert); ownedAlert=alert.id;
                devices.search(target)->device.status="Infected";
                phase=2;
                log(target,"THREAT DETECTED: "+alert.incidentType+". "+alert.severity+" alert "+std::to_string(alert.id)+" enqueued; device is Infected (red).");
            }
        } else if(phase==2) {
            Alert alert;
            while(incoming.dequeue(alert)) priority.insert(alert);
            phase=3; log(target,"Incoming FIFO alerts moved into the actual priority queue: CRITICAL before HIGH, MEDIUM and LOW.");
        } else if(phase==3) {
            if(lastIncidentId==INT_MAX) { paused=true; return "ERROR|Incident ID limit reached. Stop automated monitoring."; }
            Alert alert;
            if(!priority.remove(alert)) { phase=0; idleChecks=0; log(checked,"No pending alert; continuing normal monitoring."); return status(); }
            if(alert.id==ownedAlert) ownedAlert=0;
            target=alert.deviceId;
            Incident incident;
            incident.id=++lastIncidentId; incident.deviceId=target;
            incident.incidentType=alert.incidentType; incident.severity=alert.severity;
            incident.description=alert.description; incident.status="Investigating";
            incidents.insert(incident); currentIncident=incident.id;
            record(actions,"automatically investigated highest-priority alert "+std::to_string(alert.id));
            Node* node=devices.search(target);
            if(node==nullptr) {
                incidents.search(currentIncident)->incident.status="Resolved";
                record(actions,"historical alert reviewed; original device is no longer registered");
                currentIncident=0; phase=0; idleChecks=0;
                log(target,"Historical alert recorded and closed: original device is no longer registered; no live device was modified.");
            } else {
                node->device.status="Infected"; phase=4;
                log(target,"Incident "+std::to_string(currentIncident)+" created for the highest-priority alert; investigating infected device.");
            }
        } else if(phase==4) {
            // Capture only this response's target and newly infected neighbors.
            int beforeIds[50]; std::string beforeStates[50]; int count=0;
            for(Node* node=devices.first();node!=nullptr;node=node->next) {
                beforeIds[count]=node->device.id; beforeStates[count++]=node->device.status;
            }
            graph.propagate(devices,target); affectedCount=0;
            for(int i=0;i<count;i++) {
                Node* node=devices.search(beforeIds[i]);
                if(node->device.id==target || (beforeStates[i]=="Healthy" && node->device.status=="Infected"))
                    affected[affectedCount++]=node->device.id;
            }
            record(actions,"traversed graph and simulated one-hop threat propagation"); phase=5;
            log(target,"Simulated propagation observed. Affected devices remain red for this stage before containment.");
        } else if(phase==5) {
            for(int i=0;i<affectedCount;i++) devices.search(affected[i])->device.status="Isolated";
            record(actions,"automatically isolated affected devices; original graph edges preserved"); phase=6;
            log(target,"AUTOMATIC CONTAINMENT: affected devices isolated (gray); communication and propagation blocked.");
        } else if(phase==6) {
            phase=7;
            log(target,"Simulated cleanup and verification in progress. Devices remain isolated; their configured connections are retained.");
        } else if(phase==7) {
            for(int i=0;i<affectedCount;i++) devices.search(affected[i])->device.status="Healthy";
            incidents.search(currentIncident)->incident.status="Resolved";
            record(actions,"automatic simulated recovery completed; incident resolved and eligible connections restored");
            completed++; phase=0; idleChecks=0; currentIncident=0; affectedCount=0;
            log(target,"Threat Detected, Contained and Resolved Successfully. Devices are Healthy (green); continuous monitoring continues.");
        }
        return status();
    }
};
#endif
