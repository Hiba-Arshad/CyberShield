#include <cassert>
#include <iostream>
#include "../backend/Application.h"

std::string part(const std::string& text,int wanted) {
    int field=0; std::string value;
    for(unsigned int i=0;i<=text.size();i++) {
        if(i==text.size() || text[i]=='|') { if(field==wanted) return value; field++; value.clear(); }
        else value+=text[i];
    }
    return "";
}
void success(Application& app,const std::string& command) {
    std::string response=app.execute(command);
    if(response.compare(0,3,"OK|")!=0) { std::cerr<<command<<" -> "<<response<<"\n"; std::exit(1); }
}
void rejected(Application& app,const std::string& command) {
    assert(app.execute(command).compare(0,6,"ERROR|")==0);
}
void seed(Application& app) {
    for(int id=1;id<=3;id++) success(app,"ADD_DEVICE|"+std::to_string(id)+"|PC|10.0.0.1|Desktop|Healthy|");
    success(app,"ADD_CONNECTION|1|2|"); success(app,"ADD_CONNECTION|2|3|");
}
int phase(Application& app) { return std::atoi(part(app.execute("AUTO_STATUS|"),3).c_str()); }
void advance(Application& app,int wanted) {
    for(int i=0;i<60;i++) {
        if(phase(app)==wanted) return;
        success(app,"AUTO_TICK|");
    }
    std::cerr<<"Phase not reached: "<<wanted<<"\n"; std::exit(1);
}
void prerequisitesAndPause() {
    Application app;
    rejected(app,"AUTO_START|"); rejected(app,"AUTO_TICK|"); rejected(app,"AUTO_PAUSE|");
    seed(app); success(app,"ISOLATE_DEVICE|1|"); rejected(app,"AUTO_START|"); success(app,"RECOVER_DEVICE|1|");
    success(app,"SIM_START|"); rejected(app,"AUTO_START|"); success(app,"SIM_RESET|");
    success(app,"AUTO_START|"); rejected(app,"SIM_START|");
    for(const char* request : {"DELETE_DEVICE|1|","GENERATE_ALERT|1|Test|HIGH|Text|","PROPAGATE_THREAT|1|","UNDO_ACTION|","START_MONITORING|","NEXT_DEVICE|"}) rejected(app,request);
    success(app,"AUTO_TICK|");
    success(app,"AUTO_PAUSE|");
    unsigned long long ticks=app.automatic.tickCount(), checks=app.monitoring.checkCount();
    std::string before=app.execute("AUTO_EVENTS|");
    rejected(app,"AUTO_TICK|");
    assert(app.automatic.tickCount()==ticks && app.monitoring.checkCount()==checks && app.execute("AUTO_EVENTS|")==before);
    success(app,"AUTO_START|"); success(app,"AUTO_TICK|"); assert(app.automatic.tickCount()==ticks+1);
    success(app,"AUTO_STOP|"); success(app,"AUTO_STOP|");
    assert(!app.automatic.locked()); success(app,"UPDATE_DEVICE|1|Renamed|10.0.0.1|Desktop|Healthy|");
    std::cout<<"PASS: prerequisites, exclusive modes, edit lock, pause/resume and stop\n";
}
void thresholdsAndRealStructures() {
    Application app; seed(app);
    std::string edges=app.execute("LIST_CONNECTIONS|");
    success(app,"AUTO_START|");
    success(app,"AUTO_TICK|"); assert(app.alerts.count()==0 && app.monitoring.currentId()==2);
    success(app,"AUTO_TICK|"); assert(app.alerts.count()==0 && app.monitoring.currentId()==3);
    success(app,"AUTO_TICK|"); assert(phase(app)==1 && app.monitoring.currentId()==1);
    success(app,"AUTO_TICK|"); assert(app.alerts.count()==0);
    success(app,"AUTO_TICK|"); assert(app.alerts.count()==0);
    success(app,"AUTO_TICK|");
    assert(app.alerts.count("CRITICAL")==1 && phase(app)==2);
    int target=std::atoi(part(app.execute("AUTO_STATUS|"),5).c_str());
    assert(app.devices.search(target)->device.status=="Infected");
    assert(calculateSummary(app.devices,app.graph,app.alerts,app.priority,app.incidents).critical==1);
    success(app,"AUTO_TICK|"); assert(app.alerts.count()==0 && app.priority.count()==1);
    success(app,"AUTO_TICK|"); assert(app.priority.count()==0 && app.incidents.last()->incident.status=="Investigating");
    success(app,"AUTO_TICK|"); assert(phase(app)==5);
    success(app,"AUTO_TICK|"); assert(app.devices.search(target)->device.status=="Isolated");
    assert(app.graph.neighbors(app.devices,target)=="OK|NEIGHBORS");
    success(app,"AUTO_TICK|"); assert(app.devices.search(target)->device.status=="Isolated");
    success(app,"AUTO_TICK|");
    assert(app.automatic.resolvedCount()==1 && app.incidents.last()->incident.status=="Resolved");
    assert(app.execute("LIST_CONNECTIONS|")==edges);
    assert(app.actions.display().find("automatically isolated")!=std::string::npos);
    assert(app.actions.display().find("automatic simulated recovery")!=std::string::npos);
    for(Node* node=app.devices.first();node!=nullptr;node=node->next) assert(node->device.status=="Healthy");
    advance(app,1);
    success(app,"AUTO_TICK|"); assert(app.alerts.count()==0);
    success(app,"AUTO_TICK|"); assert(app.alerts.count("HIGH")==1);
    assert(app.alerts.display().find("Simulated malware activity")!=std::string::npos);
    for(int i=0;i<30 && app.automatic.resolvedCount()<2;i++) success(app,"AUTO_TICK|");
    assert(app.automatic.resolvedCount()==2 && app.automatic.running());
    std::string reports=app.execute("GET_REPORTS|");
    assert(reports.find("|Continuous simulation|Automatically resolved incidents|2")!=std::string::npos);
    assert(reports.find("RUNNING (continuous simulation)")!=std::string::npos);
    // Every report stays section/item/value triples, with no nested protocol delimiters.
    int delimiters=0; for(char ch:reports) if(ch=='|') delimiters++;
    assert((delimiters-1)%3==0);
    std::cout<<"PASS: normal activity, exact detection thresholds, real queues, incidents, red/gray/green response and reports\n";
}
void highestPriorityAndStoppedIncidents() {
    Application app; seed(app);
    success(app,"GENERATE_ALERT|1|Manual low|LOW|Prior pending|");
    success(app,"GENERATE_ALERT|2|Manual critical|CRITICAL|Prior pending|");
    success(app,"AUTO_START|");
    advance(app,4);
    assert(app.incidents.last()->incident.severity=="CRITICAL" && app.incidents.last()->incident.deviceId==2);
    assert(app.priority.count("LOW")==1);
    success(app,"AUTO_STOP|");
    assert(app.priority.count("LOW")==1 && app.incidents.last()->incident.status=="Resolved");
    assert(app.incidents.last()->incident.description.find("Monitoring stopped")!=std::string::npos);
    for(Node* node=app.devices.first();node!=nullptr;node=node->next) assert(node->device.status=="Healthy");
    std::cout<<"PASS: global severity processing and explicit partial-response stop history\n";
}
void stopEveryPhaseAndRepeat() {
    for(int wanted=0;wanted<=7;wanted++) {
        Application app; seed(app);
        std::string edges=app.execute("LIST_CONNECTIONS|");
        success(app,"AUTO_START|"); advance(app,wanted);
        // A separate pending alert stands for an external incoming event. Stop must preserve it.
        Alert other; other.id=++app.lastAlertId; other.deviceId=1; other.incidentType="Unrelated"; other.severity="LOW"; other.description="Preserve";
        app.alerts.enqueue(other);
        success(app,"AUTO_STOP|");
        assert(app.alerts.count()==1 && app.alerts.display().find("Unrelated")!=std::string::npos);
        assert(app.priority.count()==0 && !app.automatic.locked());
        assert(app.execute("LIST_CONNECTIONS|")==edges);
        for(Node* node=app.devices.first();node!=nullptr;node=node->next) assert(node->device.status=="Healthy");
        success(app,"AUTO_START|");
        for(int tick=0;tick<250;tick++) success(app,"AUTO_TICK|");
        assert(app.automatic.resolvedCount()>10);
        int delimiterCount=0; for(char ch:app.execute("AUTO_EVENTS|")) if(ch=='|') delimiterCount++;
        assert(delimiterCount<=91); // Bounded thirty-row activity buffer.
        success(app,"AUTO_STOP|");
    }
    Application app; seed(app);
    app.lastAlertId=INT_MAX; success(app,"AUTO_START|"); advance(app,1);
    for(int i=0;i<2;i++) success(app,"AUTO_TICK|");
    rejected(app,"AUTO_TICK|"); assert(!app.automatic.running()); success(app,"AUTO_STOP|");
    std::cout<<"PASS: safe stop at every phase, preserved pending data, repeated cycles, bounded feed and ID exhaustion\n";
}
int main() { prerequisitesAndPause(); thresholdsAndRealStructures(); highestPriorityAndStoppedIncidents(); stopEveryPhaseAndRepeat(); std::cout<<"All continuous monitoring checks passed.\n"; }
