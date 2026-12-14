#include <cassert>
#include <iostream>
#include "../backend/Application.h"

void expect(Application& app, const std::string& command, const std::string& response) {
    std::string actual=app.execute(command);
    if(actual!=response) { std::cerr<<command<<"\nExpected: "<<response<<"\nActual: "<<actual<<"\n"; std::exit(1); }
}
void ok(Application& app,const std::string& command) {
    std::string result=app.execute(command);
    if(result.compare(0,3,"OK|")!=0) { std::cerr<<command<<" -> "<<result<<"\n"; std::exit(1); }
}
void error(Application& app,const std::string& command) {
    if(app.execute(command).compare(0,6,"ERROR|")!=0) { std::cerr<<"Expected error: "<<command<<"\n"; std::exit(1); }
}
void add(Application& app,int id) { ok(app,"ADD_DEVICE|"+std::to_string(id)+"|PC|10.0.0.1|Desktop|Healthy|"); }

void deviceAndMonitoringChecks() {
    Application app;
    expect(app,"LIST_DEVICES|","OK|DEVICES");
    error(app,"SEARCH_DEVICE|1|"); error(app,"DELETE_DEVICE|1|");
    error(app,"ADD_DEVICE|0|PC|10.0.0.1|PC|Healthy|");
    error(app,"ADD_DEVICE|x|PC|10.0.0.1|PC|Healthy|");
    error(app,"ADD_DEVICE|2147483648|PC|10.0.0.1|PC|Healthy|");
    error(app,"ADD_DEVICE|1|PC|300.0.0.1|PC|Healthy|");
    error(app,"ADD_DEVICE|1| |10.0.0.1|PC|Healthy|");
    expect(app,"CURRENT_MONITOR|","OK|MONITOR|EMPTY"); error(app,"NEXT_DEVICE|");
    for(int id=1;id<=4;id++) add(app,id);
    error(app,"ADD_DEVICE|1|PC|10.0.0.1|PC|Healthy|");
    error(app,"NEXT_DEVICE|");
    ok(app,"START_MONITORING|");
    assert(app.monitoring.currentId()==1);
    for(int id=2;id<=4;id++) { ok(app,"NEXT_DEVICE|"); assert(app.monitoring.currentId()==id); }
    ok(app,"NEXT_DEVICE|"); assert(app.monitoring.currentId()==1);
    ok(app,"UPDATE_DEVICE|2|Renamed|10.1.1.1|PC|Isolated|");
    assert(app.devices.search(2)->device.name=="Renamed");
    ok(app,"DELETE_DEVICE|4|"); // Head of device list, tail of monitoring list.
    ok(app,"DELETE_DEVICE|1|"); // Tail of device list, current monitoring node.
    assert(app.monitoring.currentId()==2);
    ok(app,"DELETE_DEVICE|2|"); ok(app,"DELETE_DEVICE|3|");
    assert(app.devices.first()==nullptr && app.monitoring.empty());
    assert(app.devices.search(2)==nullptr);
    add(app,2147483647); ok(app,"START_MONITORING|");
    ok(app,"NEXT_DEVICE|"); assert(app.monitoring.currentId()==2147483647);
    std::cout<<"PASS: singly linked list, validation, duplicate prevention, circular list and endpoint deletion\n";
}
void graphChecks() {
    Application app;
    expect(app,"GET_NETWORK|","OK|NETWORK|0|CONNECTIONS");
    error(app,"ADD_CONNECTION|1|2|");
    for(int id=1;id<=4;id++) add(app,id);
    ok(app,"ADD_CONNECTION|1|2|"); ok(app,"ADD_CONNECTION|2|3|"); ok(app,"ADD_CONNECTION|3|1|");
    error(app,"ADD_CONNECTION|2|1|"); error(app,"ADD_CONNECTION|1|1|");
    error(app,"ADD_CONNECTION|1|99|");
    std::string edges=app.execute("LIST_CONNECTIONS|");
    ok(app,"ISOLATE_DEVICE|2|"); expect(app,"CHECK_CONNECTION|1|2|","OK|NO");
    ok(app,"PROPAGATE_THREAT|1|");
    assert(app.devices.search(3)->device.status=="Infected");
    assert(app.devices.search(2)->device.status=="Isolated");
    assert(app.devices.search(4)->device.status=="Healthy");
    error(app,"PROPAGATE_THREAT|2|");
    ok(app,"RECOVER_DEVICE|2|");
    assert(app.execute("LIST_CONNECTIONS|")==edges);
    ok(app,"REMOVE_CONNECTION|1|2|"); ok(app,"ISOLATE_DEVICE|1|"); ok(app,"RECOVER_DEVICE|1|");
    expect(app,"CHECK_CONNECTION|1|2|","OK|NO");
    ok(app,"DELETE_DEVICE|3|"); expect(app,"LIST_CONNECTIONS|","OK|CONNECTIONS");
    std::cout<<"PASS: graph, cycles, propagation, isolation, recovery and connection cleanup\n";
}
void alertHistoryAndStackChecks() {
    Application app; add(app,1);
    expect(app,"LIST_ALERTS|","OK|ALERTS"); expect(app,"LIST_PRIORITY|","OK|PRIORITY");
    expect(app,"LIST_INCIDENTS|","OK|INCIDENTS"); expect(app,"LIST_ACTIONS|","OK|ACTIONS");
    error(app,"DEQUEUE_ALERT|"); error(app,"INVESTIGATE_ALERT|"); error(app,"PREVIOUS_INCIDENT|");
    error(app,"NEXT_INCIDENT|"); error(app,"POP_ACTION|"); error(app,"UNDO_ACTION|");
    const char* severities[5]={"LOW","CRITICAL","HIGH","CRITICAL","MEDIUM"};
    for(int i=0;i<5;i++) ok(app,std::string("GENERATE_ALERT|1|Simulation|")+severities[i]+"|Description|");
    assert(app.alerts.display().find("ALERTS|1|1|Simulation|LOW")==0);
    ok(app,"PRIORITIZE_ALERTS|"); expect(app,"LIST_ALERTS|","OK|ALERTS");
    int alertOrder[5]={2,4,3,5,1};
    for(int i=0;i<5;i++) {
        ok(app,"INVESTIGATE_ALERT|");
        assert(app.incidents.last()->incident.id==i+1);
        InvestigationAction action; assert(app.actions.peek(action));
        assert(action.description=="Investigated alert "+std::to_string(alertOrder[i]));
    }
    error(app,"INVESTIGATE_ALERT|");
    for(int id=4;id>=1;id--) { ok(app,"PREVIOUS_INCIDENT|"); assert(app.incidents.currentRecord().find("INCIDENT|"+std::to_string(id)+"|")==0); }
    error(app,"PREVIOUS_INCIDENT|"); ok(app,"NEXT_INCIDENT|"); ok(app,"SEARCH_INCIDENT|3|");
    error(app,"SEARCH_INCIDENT|99|");
    ok(app,"SET_INCIDENT_STATUS|3|Resolved|"); ok(app,"SET_INCIDENT_STATUS|3|Open|");
    ok(app,"UNDO_ACTION|"); assert(app.incidents.search(3)->incident.status=="Resolved");
    ok(app,"UNDO_ACTION|"); assert(app.incidents.search(3)->incident.status=="Investigating");
    error(app,"UNDO_ACTION|");
    ok(app,"SET_INCIDENT_STATUS|3|Resolved|"); ok(app,"POP_ACTION|");
    assert(app.incidents.search(3)->incident.status=="Resolved");
    ok(app,"DELETE_DEVICE|1|"); assert(app.incidents.search(3)!=nullptr);
    Incident duplicate=app.incidents.search(3)->incident;
    assert(!app.incidents.insert(duplicate));
    // Removal of hashing removes the old 211-record incident cap.
    for(int id=6;id<=230;id++) { duplicate.id=id; assert(app.incidents.insert(duplicate)); }
    assert(app.incidents.search(230)!=nullptr && app.incidents.search(231)==nullptr);
    std::cout<<"PASS: FIFO, stable priority order, doubly linked history, linear search and stack undo/pop\n";
}
void simulationAndSummaryChecks() {
    Application app;
    error(app,"SIM_START|"); add(app,1); add(app,2); ok(app,"ADD_CONNECTION|1|2|");
    std::string edges=app.execute("LIST_CONNECTIONS|");
    for(int run=0;run<2;run++) {
        ok(app,"SIM_START|"); ok(app,"SIM_PAUSE|"); error(app,"SIM_STEP|");
        error(app,"DELETE_DEVICE|1|"); ok(app,"SIM_START|");
        for(int step=0;step<14;step++) {
            if(app.simulation.status().find("|COMPLETE|")!=std::string::npos) break;
            ok(app,"SIM_STEP|");
        }
        assert(app.simulation.status().find("Threat Detected, Contained and Resolved Successfully.")!=std::string::npos);
        assert(app.execute("LIST_CONNECTIONS|")==edges);
        assert(app.devices.search(1)->device.status=="Healthy");
    }
    assert(app.incidents.search(2)->incident.status=="Resolved");
    ok(app,"SIM_START|");
    for(int i=0;i<9;i++) ok(app,"SIM_STEP|");
    ok(app,"SIM_RESET|");
    assert(!app.simulation.locked()); assert(app.execute("LIST_CONNECTIONS|")==edges);
    Summary summary=calculateSummary(app.devices,app.graph,app.alerts,app.priority,app.incidents);
    assert(summary.devices==2 && summary.connected==2 && summary.threats==0 && summary.isolated==0);
    assert(app.execute("GET_REPORTS|").find("|Device summary|Registered|2")!=std::string::npos);
    std::cout<<"PASS: repeated demonstration, pause/reset, dashboard and reports\n";
}
int main() {
    deviceAndMonitoringChecks(); graphChecks(); alertHistoryAndStackChecks(); simulationAndSummaryChecks();
    std::cout<<"All native C++ core checks passed. No hashing is used.\n";
}
