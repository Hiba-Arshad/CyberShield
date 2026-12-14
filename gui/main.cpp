#ifndef UNICODE
#define UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commctrl.h>
#include <uxtheme.h>
#include <dwmapi.h>
#include <cmath>
#include <fstream>
#include "../backend/Application.h"

// Win32 controls are presentation only; Application owns all seven structures.
Application app;
HWND windowHandle, headerLabel, messageLabel, detailLabel;
HWND navigation[7], fields[6], tables[3], graphCanvas;
HWND pageControls[80];
int pageControlCount = 0;
int page = 0;
HFONT normalFont, titleFont;
HBRUSH backgroundBrush, surfaceBrush;
COLORREF background = RGB(11,18,32), surface = RGB(22,35,57);
COLORREF textColor = RGB(226,232,240), accent = RGB(86,219,197);
bool lastError = false;
UINT simulationInterval = 1800;
UINT monitoringInterval = 1800;
const wchar_t* pageNames[7] = {L"Dashboard", L"Devices", L"Network", L"Monitoring", L"Investigations", L"Reports", L"Demonstration"};

// Strings are presentation/protocol fields, not containers replacing our DSAs.
std::string fieldAt(const std::string& value, int wanted) {
    int field = 0;
    std::string result;
    for (unsigned int i = 0; i <= value.size(); i++) {
        if (i == value.size() || value[i] == '|') {
            if (field == wanted) return result;
            field++;
            result.clear();
        } else result += value[i];
    }
    return "";
}
std::wstring wide(const std::string& value) {
    if (value.empty()) return L"";
    int size = MultiByteToWideChar(CP_UTF8, 0, value.c_str(), -1, nullptr, 0);
    std::wstring result(size, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, value.c_str(), -1, &result[0], size);
    result.resize(size - 1);
    return result;
}
std::string input(int index) {
    int length = GetWindowTextLengthW(fields[index]);
    std::wstring value(length + 1, L'\0');
    GetWindowTextW(fields[index], &value[0], length + 1);
    int size = WideCharToMultiByte(CP_UTF8, 0, value.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string result(size, '\0');
    WideCharToMultiByte(CP_UTF8, 0, value.c_str(), -1, &result[0], size, nullptr, nullptr);
    result.resize(size - 1);
    return result;
}
void setField(int index, const std::string& value) { SetWindowTextW(fields[index], wide(value).c_str()); }

HWND control(const wchar_t* kind, const wchar_t* title, DWORD style, int id) {
    HWND handle = CreateWindowExW(0, kind, title, WS_CHILD | WS_VISIBLE | style,
        0,0,100,25, windowHandle, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), GetModuleHandleW(nullptr), nullptr);
    SendMessageW(handle, WM_SETFONT, reinterpret_cast<WPARAM>(normalFont), TRUE);
    pageControls[pageControlCount++] = handle;
    return handle;
}
void place(HWND handle, int x, int y, int width, int height) {
    MoveWindow(handle, x,y,width,height, TRUE);
}
void button(const wchar_t* title, int id, int x, int y, int width = 128) {
    place(control(L"BUTTON",title,BS_OWNERDRAW | WS_TABSTOP,id),x,y,width,30);
}
void formField(int index, const wchar_t* label, const wchar_t* initial, int x, int y, int width, bool choice = false) {
    place(control(L"STATIC",label,0,0), x,y,width,20);
    if (choice) {
        fields[index] = control(L"COMBOBOX",L"",CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP,200+index);
        const wchar_t* severity[4] = {L"LOW",L"MEDIUM",L"HIGH",L"CRITICAL"};
        const wchar_t* statuses[3] = {L"Open",L"Investigating",L"Resolved"};
        for (int i = 0; i < (page == 4 ? 3 : 4); i++)
            SendMessageW(fields[index],CB_ADDSTRING,0,reinterpret_cast<LPARAM>(page == 4 ? statuses[i] : severity[i]));
        SendMessageW(fields[index],CB_SETCURSEL,page == 4 ? 2 : 0,0);
        place(fields[index],x,y+21,width,200);
    } else {
        fields[index] = control(L"EDIT",initial,WS_BORDER | ES_AUTOHSCROLL | WS_TABSTOP,200+index);
        SendMessageW(fields[index],EM_SETLIMITTEXT,110,0);
        place(fields[index],x,y+21,width,27);
    }
}
void makeTable(int index, const wchar_t* columns, int width = 145) {
    tables[index] = control(WC_LISTVIEWW,L"",LVS_REPORT | LVS_SINGLESEL | WS_BORDER | WS_TABSTOP,300+index);
    ListView_SetExtendedListViewStyle(tables[index],LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_GRIDLINES);
    ListView_SetBkColor(tables[index],surface);
    ListView_SetTextBkColor(tables[index],surface);
    ListView_SetTextColor(tables[index],textColor);
    SetWindowTheme(tables[index],L"DarkMode_Explorer",nullptr);
    std::wstring names = columns, name;
    int column = 0;
    for (unsigned int i = 0; i <= names.size(); i++) {
        if (i == names.size() || names[i] == L'|') {
            LVCOLUMNW item = {};
            item.mask = LVCF_TEXT | LVCF_WIDTH;
            item.pszText = &name[0]; item.cx = width;
            ListView_InsertColumn(tables[index],column++,&item);
            name.clear();
        } else name += names[i];
    }
}
void fillTable(HWND table, const std::string& response, int start, int columns) {
    ListView_DeleteAllItems(table);
    int index = start, row = 0;
    while (!fieldAt(response,index).empty()) {
        for (int col = 0; col < columns; col++) {
            std::wstring value = wide(fieldAt(response,index++));
            if (col == 0) {
                LVITEMW item = {}; item.mask = LVIF_TEXT; item.iItem = row; item.pszText = &value[0];
                ListView_InsertItem(table,&item);
            } else ListView_SetItemText(table,row,col,&value[0]);
        }
        row++;
    }
}
void refresh();
void showPage(int nextPage);
void action(int id);

// Presentation only: keep the original response intact for forms and tables.
std::string readableResponse(const std::string& response, const std::string& request = "") {
    std::string kind=fieldAt(response,1);
    std::string command=fieldAt(request,0);
    if(fieldAt(response,0)=="ERROR") {
        std::string message=response.substr(response.find('|')+1);
        for(unsigned int i=0;i<message.size();i++) if(message[i]=='|') message[i]=' ';
        return message;
    }
    if(kind=="DEVICES" || kind=="MONITOR") {
        std::string id=fieldAt(response,2);
        if(kind=="MONITOR" && id=="EMPTY") return "No registered devices to monitor.";
        if(kind=="MONITOR" && id=="STOPPED") return "Monitoring has not started. Click Start Monitoring.";
        if(id.empty()) return "No devices registered.";
        return std::string(kind=="MONITOR" ? "Current device #" : "Device #")+id+": "+fieldAt(response,3)+
            " ("+fieldAt(response,4)+") - "+fieldAt(response,5)+" - Status: "+fieldAt(response,6);
    }
    if(kind=="INCIDENT") {
        if(fieldAt(response,2)=="EMPTY") return "No incidents recorded yet.";
        return "Incident #"+fieldAt(response,2)+" - Device #"+fieldAt(response,3)+": "+fieldAt(response,4)+
            " - Severity: "+fieldAt(response,5)+" - Status: "+fieldAt(response,6);
    }
    if(kind=="NEIGHBORS") {
        if(fieldAt(response,2).empty()) return "No actively connected neighboring devices.";
        std::string message="Connected device IDs: ";
        for(int i=2;!fieldAt(response,i).empty();i++) {
            if(i>2) message+=", ";
            message+=fieldAt(response,i);
        }
        return message+".";
    }
    if(kind=="CONNECTIONS") {
        int count=0;
        for(int i=2;!fieldAt(response,i).empty();i+=3) count++;
        return count==0 ? "No configured network connections." : std::to_string(count)+" configured connection(s). See the network table for active or blocked states.";
    }
    if(kind=="DEQUEUED") return "Removed oldest alert #"+fieldAt(response,2)+" for device #"+fieldAt(response,3)+
        ": "+fieldAt(response,4)+" ("+fieldAt(response,5)+").";
    if(kind=="POPPED") return "Removed latest action log entry for incident #"+fieldAt(response,2)+
        ": "+fieldAt(response,3)+". The incident itself is unchanged.";
    if(kind=="SIMULATION") return fieldAt(response,7);
    if(kind=="AUTOMONITOR") return "Monitoring "+fieldAt(response,2)+" / tick "+fieldAt(response,4)+
        " / resolved "+fieldAt(response,6)+": "+fieldAt(response,7);
    if((kind=="YES" || kind=="NO") && command=="DEVICE_EXISTS")
        return "Device ID "+fieldAt(request,1)+(kind=="YES" ? " exists." : " was not found.");
    if((kind=="YES" || kind=="NO") && command=="CHECK_CONNECTION")
        return "Devices "+fieldAt(request,1)+" and "+fieldAt(request,2)+
            (kind=="YES" ? " have an active connection." : " do not have an active connection.");
    // Other responses already contain prose; never expose protocol separators.
    std::string message=response.substr(response.find('|')+1);
    for(unsigned int i=0;i<message.size();i++) if(message[i]=='|') message[i]=' ';
    return message;
}

std::string run(const std::string& request) {
    std::string response = app.execute(request);
    lastError = response.compare(0,6,"ERROR|") == 0;
    std::string message = readableResponse(response,request);
    SetWindowTextW(messageLabel,wide((lastError ? "ERROR: " : "SUCCESS: ") + message).c_str());
    InvalidateRect(messageLabel,nullptr,TRUE);
    return response;
}

LRESULT CALLBACK GraphProc(HWND canvas, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == WM_PAINT) {
        PAINTSTRUCT paint; HDC dc = BeginPaint(canvas,&paint);
        RECT bounds; GetClientRect(canvas,&bounds); FillRect(dc,&bounds,backgroundBrush);
        SelectObject(dc,normalFont); SetBkMode(dc,TRANSPARENT); SetTextColor(dc,textColor);
        std::string data = app.execute("GET_NETWORK|");
        int count = std::atoi(fieldAt(data,2).c_str());
        int ids[50]; POINT locations[50]; std::string names[50], statuses[50];
        int width = bounds.right, height = bounds.bottom;
        for (int i = 0; i < count; i++) {
            ids[i] = std::atoi(fieldAt(data,3+i*3).c_str());
            names[i] = fieldAt(data,4+i*3); statuses[i] = fieldAt(data,5+i*3);
            // Coordinates only: every edge/state was already computed in C++ core.
            double angle = 6.28318530718 * i / count;
            locations[i].x = width/2 + static_cast<int>((width/2-80) * std::cos(angle));
            locations[i].y = height/2-15 + static_cast<int>((height/2-65) * std::sin(angle));
        }
        for (int field = 4+count*3; !fieldAt(data,field).empty(); field += 3) {
            int first = std::atoi(fieldAt(data,field).c_str()), second = std::atoi(fieldAt(data,field+1).c_str());
            int a = -1, b = -1;
            for (int i = 0; i < count; i++) { if (ids[i] == first) a=i; if (ids[i] == second) b=i; }
            if (a < 0 || b < 0) continue;
            bool blocked = fieldAt(data,field+2) == "BLOCKED";
            HPEN pen = CreatePen(blocked ? PS_DASH : PS_SOLID,1,blocked ? RGB(156,163,175) : RGB(116,184,255));
            HGDIOBJ old = SelectObject(dc,pen);
            MoveToEx(dc,locations[a].x,locations[a].y,nullptr); LineTo(dc,locations[b].x,locations[b].y);
            SelectObject(dc,old); DeleteObject(pen);
        }
        for (int i = 0; i < count; i++) {
            COLORREF color = statuses[i] == "Infected" ? RGB(223,69,69) : statuses[i] == "Isolated" ? RGB(156,163,175) : RGB(57,167,119);
            HBRUSH brush = CreateSolidBrush(color); HGDIOBJ old = SelectObject(dc,brush);
            int x=locations[i].x,y=locations[i].y; Ellipse(dc,x-23,y-23,x+23,y+23);
            SelectObject(dc,old); DeleteObject(brush);
            RECT label = {x-25,y-12,x+25,y+15};
            DrawTextW(dc,wide(std::to_string(ids[i])).c_str(),-1,&label,DT_CENTER | DT_SINGLELINE);
            label = {x-75,y+25,x+75,y+65};
            DrawTextW(dc,wide(names[i]+"\n"+statuses[i]).c_str(),-1,&label,DT_CENTER | DT_WORD_ELLIPSIS);
        }
        if (count == 0) { RECT label = {20,20,width-20,70}; DrawTextW(dc,L"No devices. Register devices, then connect their IDs.",-1,&label,DT_LEFT); }
        EndPaint(canvas,&paint); return 0;
    }
    return DefWindowProcW(canvas,message,wParam,lParam);
}
void createGraph() {
    graphCanvas = control(L"CyberShieldGraph",L"",0,400);
}
void showPage(int nextPage) {
    for (int i=0;i<pageControlCount;i++) DestroyWindow(pageControls[i]);
    pageControlCount=0; page=nextPage; graphCanvas=nullptr; detailLabel=nullptr;
    for(int i=0;i<6;i++) fields[i]=nullptr;
    for(int i=0;i<3;i++) tables[i]=nullptr;
    RECT rect; GetClientRect(windowHandle,&rect); int w=rect.right;
    int cell=(w-48)/5;
    if(page==0) {
        detailLabel=control(L"STATIC",L"",0,0);
        button(L"Run Full Simulation",100,24,215,175);
        button(L"Refresh Dashboard",101,210,215,160);
        makeTable(0,L"Incident ID|Device ID|Incident type|Severity|Status|Description");
    } else if(page==1) {
        formField(0,L"Device ID",L"",24,133,cell-8);
        formField(1,L"Device name",L"",24+cell,133,cell-8);
        formField(2,L"IPv4 address",L"",24+cell*2,133,cell-8);
        formField(3,L"Device type",L"Desktop",24+cell*3,133,cell-8);
        formField(4,L"Security status",L"Healthy",24+cell*4,133,cell-8);
        const wchar_t* titles[8]={L"Add Device",L"Update",L"Delete by ID",L"Search by ID",L"ID Exists?",L"Isolate",L"Recover",L"Display All"};
        for(int i=0;i<8;i++) button(titles[i],110+i,24+i*112,194,106);
        makeTable(0,L"ID|Name|IP address|Device type|Security status",175);
    } else if(page==2) {
        formField(0,L"Source ID",L"",24,133,150); formField(1,L"Target ID",L"",190,133,150);
        button(L"Start Monitoring",170,360,151,155);
        button(L"Pause Monitoring",171,527,151,155);
        button(L"Stop Monitoring",172,694,151,155);
        const wchar_t* titles[7]={L"Connect",L"Disconnect",L"Check",L"Neighbors",L"List Edges",L"Propagate",L"Refresh"};
        for(int i=0;i<7;i++) button(titles[i],120+i,24+i*130,194,122);
        createGraph(); makeTable(0,L"Edge From|Edge To|State",105);
        makeTable(1,L"Tick|Device|Live simulated activity",105);
        ListView_SetColumnWidth(tables[1],0,45); ListView_SetColumnWidth(tables[1],1,55); ListView_SetColumnWidth(tables[1],2,650);
        makeTable(2,L"Incident|Device|Investigation status",105);
    } else if(page==3) {
        button(L"Start Monitoring",130,24,133,150); button(L"Next Device",131,185,133); button(L"Current Device",132,324,133,145);
        button(L"Pause Monitoring",171,480,133,155); button(L"Stop Monitoring",172,647,133,155);
        detailLabel=control(L"STATIC",L"",0,0);
        formField(0,L"Device ID",L"",24,205,cell-8);
        formField(1,L"Incident type",L"Simulated activity",24+cell,205,cell-8);
        formField(2,L"Severity",L"LOW",24+cell*2,205,cell-8,true);
        formField(3,L"Description",L"Manual simulation",24+cell*3,205,cell*2-8);
        button(L"Generate Alert",133,24,263,150); button(L"Dequeue Oldest",134,185,263,150); button(L"Refresh Alerts",135,346,263,145);
        makeTable(0,L"Alert ID|Device ID|Incident type|Severity|Description",165);
    } else if(page==4) {
        formField(0,L"Incident ID",L"",24,133,130); formField(1,L"Investigation status",L"Resolved",170,133,170,true);
        const wchar_t* titles[9]={L"Prioritize",L"Investigate",L"Previous",L"Next",L"Search",L"Set Status",L"Undo",L"Pop Log",L"Refresh"};
        for(int i=0;i<9;i++) button(titles[i],140+i,24+i*100,194,94);
        detailLabel=control(L"STATIC",L"",0,0);
        makeTable(0,L"Alert ID|Device ID|Incident type|Severity|Description");
        makeTable(1,L"Incident ID|Device ID|Incident type|Severity|Status|Description");
        makeTable(2,L"Incident ID|Action|Old status|New status|Undoable");
    } else if(page==5) {
        button(L"Refresh Reports",150,24,133,160); makeTable(0,L"Section|Item|Value",300);
    } else {
        button(L"Start / Resume",160,24,133,155); button(L"Pause",161,190,133,110); button(L"Reset",162,312,133,110);
        detailLabel=control(L"STATIC",L"",0,0); createGraph();
        makeTable(0,L"Incoming alert|Device|Type|Severity|Description");
        makeTable(1,L"Priority alert|Device|Type|Severity|Description");
        makeTable(2,L"Incident ID|Device|Type|Severity|Status|Description");
    }
    // WM_SIZE applies the table/canvas sizes; controls use a stable form layout.
    SendMessageW(windowHandle,WM_SIZE,0,0); refresh();
    InvalidateRect(windowHandle,nullptr,TRUE);
}
void layout() {
    RECT r; GetClientRect(windowHandle,&r); int w=r.right,h=r.bottom;
    place(headerLabel,24,15,w-48,30); place(messageLabel,24,51,w-48,35);
    int navWidth=(w-48)/7;
    for(int i=0;i<7;i++) place(navigation[i],24+i*navWidth,91,navWidth-5,30);
    if(page==0) { place(detailLabel,24,135,w-48,70); place(tables[0],24,258,w-48,h-280); }
    if(page==1) place(tables[0],24,240,w-48,h-264);
    if(page==2) {
        int available=h-265, edgesHeight=available/4, incidentsHeight=available/3;
        place(graphCanvas,24,240,w-410,available);
        place(tables[0],w-370,240,346,edgesHeight);
        place(tables[1],w-370,248+edgesHeight,346,available-edgesHeight-incidentsHeight-16);
        place(tables[2],w-370,h-25-incidentsHeight,346,incidentsHeight);
    }
    if(page==3) { place(detailLabel,24,174,w-48,25); place(tables[0],24,305,w-48,h-329); }
    if(page==4) {
        place(detailLabel,24,235,w-48,35);
        int left=(w-60)/3;
        place(tables[0],24,280,left,h-304);
        place(tables[1],36+left,280,w-left-60,(h-310)/2);
        place(tables[2],36+left,290+(h-310)/2,w-left-60,(h-310)/2);
    }
    if(page==5) place(tables[0],24,178,w-48,h-202);
    if(page==6) {
        place(detailLabel,24,174,w-48,60); place(graphCanvas,24,242,w-48,h-435);
        int col=(w-64)/3;
        for(int i=0;i<3;i++) place(tables[i],24+i*(col+8),h-180,col,155);
    }
}
void refresh() {
    if(page==0) {
        Summary s=calculateSummary(app.devices,app.graph,app.alerts,app.priority,app.incidents);
        std::string line="NETWORK STATUS: "+s.networkStatus+"\nRegistered: "+std::to_string(s.devices)+"    Connected: "+std::to_string(s.connected)+"    Infected: "+std::to_string(s.threats)+"    Isolated: "+std::to_string(s.isolated)+"    Critical alerts: "+std::to_string(s.critical);
        SetWindowTextW(detailLabel,wide(line).c_str());
        fillTable(tables[0],app.execute("GET_DASHBOARD|"),9,6);
    } else if(page==1) fillTable(tables[0],app.execute("LIST_DEVICES|"),2,5);
    else if(page==2) {
        fillTable(tables[0],app.execute("LIST_CONNECTIONS|"),2,3);
        fillTable(tables[1],app.execute("AUTO_EVENTS|"),2,3);
        ListView_DeleteAllItems(tables[2]);
        IncidentNode* node=app.incidents.last(); int row=0;
        while(node!=nullptr && row<10) {
            std::wstring id=wide(std::to_string(node->incident.id));
            LVITEMW item={}; item.mask=LVIF_TEXT; item.iItem=row; item.pszText=&id[0]; ListView_InsertItem(tables[2],&item);
            std::wstring device=wide(std::to_string(node->incident.deviceId)), status=wide(node->incident.status);
            ListView_SetItemText(tables[2],row,1,&device[0]); ListView_SetItemText(tables[2],row,2,&status[0]);
            node=node->previous; row++;
        }
    }
    else if(page==3) {
        SetWindowTextW(detailLabel,wide(readableResponse(app.execute("CURRENT_MONITOR|"))).c_str());
        fillTable(tables[0],app.execute("LIST_ALERTS|"),2,5);
    } else if(page==4) {
        fillTable(tables[0],app.execute("LIST_PRIORITY|"),2,5);
        fillTable(tables[1],app.execute("LIST_INCIDENTS|"),2,6);
        fillTable(tables[2],app.execute("LIST_ACTIONS|"),2,5);
        SetWindowTextW(detailLabel,wide(readableResponse(app.execute("CURRENT_INCIDENT|"))).c_str());
    } else if(page==5) fillTable(tables[0],app.execute("GET_REPORTS|"),2,3);
    else {
        std::string state=app.execute("SIM_STATUS|");
        std::string label=fieldAt(state,2)+" - Stage "+fieldAt(state,3)+"/12 - Target "+fieldAt(state,4)+" - Failed logins "+fieldAt(state,5)+"/3\n"+fieldAt(state,7);
        SetWindowTextW(detailLabel,wide(label).c_str());
        fillTable(tables[0],app.execute("LIST_ALERTS|"),2,5);
        fillTable(tables[1],app.execute("LIST_PRIORITY|"),2,5);
        fillTable(tables[2],app.execute("LIST_INCIDENTS|"),2,6);
    }
    if(graphCanvas) InvalidateRect(graphCanvas,nullptr,TRUE);
}
void action(int id) {
    std::string response;
    if(id==100) { response=run("SIM_START|"); if(!lastError) { showPage(6); SetTimer(windowHandle,1,simulationInterval,nullptr); } }
    else if(id==101 || id==117 || id==126 || id==135 || id==148 || id==150) refresh();
    else if(id>=110 && id<=116) {
        const char* commands[7]={"ADD_DEVICE","UPDATE_DEVICE","DELETE_DEVICE","SEARCH_DEVICE","DEVICE_EXISTS","ISOLATE_DEVICE","RECOVER_DEVICE"};
        std::string request=std::string(commands[id-110])+"|"+input(0)+"|";
        if(id==110 || id==111) for(int i=1;i<5;i++) request+=input(i)+"|";
        response=run(request);
        if(id==113 && !lastError) for(int i=0;i<5;i++) setField(i,fieldAt(response,i+2));
    } else if(id>=120 && id<=125) {
        const char* commands[6]={"ADD_CONNECTION","REMOVE_CONNECTION","CHECK_CONNECTION","CONNECTED_DEVICES","LIST_CONNECTIONS","PROPAGATE_THREAT"};
        std::string request=std::string(commands[id-120])+"|";
        if(id!=124) request+=input(0)+"|";
        if(id<=122) request+=input(1)+"|";
        run(request);
    } else if(id>=130 && id<=134) {
        if(id==130) {
            response=run("AUTO_START|");
            if(!lastError) { showPage(2); SetTimer(windowHandle,2,monitoringInterval,nullptr); }
        }
        if(id==131) run("NEXT_DEVICE|");
        if(id==132) run("CURRENT_MONITOR|");
        if(id==133) run("GENERATE_ALERT|"+input(0)+"|"+input(1)+"|"+input(2)+"|"+input(3)+"|");
        if(id==134) run("DEQUEUE_ALERT|");
    } else if(id>=140 && id<=147) {
        const char* commands[8]={"PRIORITIZE_ALERTS","INVESTIGATE_ALERT","PREVIOUS_INCIDENT","NEXT_INCIDENT","SEARCH_INCIDENT","SET_INCIDENT_STATUS","UNDO_ACTION","POP_ACTION"};
        std::string request=std::string(commands[id-140])+"|";
        if(id==144 || id==145) request+=input(0)+"|";
        if(id==145) request+=input(1)+"|";
        response=run(request);
        if(!lastError) setField(0,fieldAt(app.execute("CURRENT_INCIDENT|"),2));
    } else if(id==160) { response=run("SIM_START|"); if(!lastError) SetTimer(windowHandle,1,simulationInterval,nullptr); }
    else if(id==161) { KillTimer(windowHandle,1); run("SIM_PAUSE|"); }
    else if(id==162) { KillTimer(windowHandle,1); run("SIM_RESET|"); }
    else if(id==170) {
        response=run("AUTO_START|");
        if(!lastError) { showPage(2); SetTimer(windowHandle,2,monitoringInterval,nullptr); }
    }
    else if(id==171) { KillTimer(windowHandle,2); run("AUTO_PAUSE|"); }
    else if(id==172) { KillTimer(windowHandle,2); run("AUTO_STOP|"); }
    refresh();
}
LRESULT CALLBACK WindowProc(HWND hwnd,UINT message,WPARAM wParam,LPARAM lParam) {
    if(message==WM_GETMINMAXINFO) {
        MINMAXINFO* limits=reinterpret_cast<MINMAXINFO*>(lParam);
        limits->ptMinTrackSize.x=980; limits->ptMinTrackSize.y=650;
        return 0;
    }
    if(message==WM_SIZE) { if(headerLabel) layout(); return 0; }
    if(message==WM_COMMAND) {
        int id=LOWORD(wParam);
        if(id>=10 && id<17) showPage(id-10);
        else if(id>=100 && id<200) action(id);
        return 0;
    }
    if(message==WM_TIMER && wParam==1) {
        std::string response=run("SIM_STEP|");
        if(lastError || fieldAt(response,2)!="RUNNING") KillTimer(hwnd,1);
        refresh(); return 0;
    }
    if(message==WM_TIMER && wParam==2) {
        // A previously posted timer message after Pause/Stop must not advance state.
        if(!app.automatic.running()) { KillTimer(hwnd,2); return 0; }
        std::string response=run("AUTO_TICK|");
        if(lastError || fieldAt(response,2)!="RUNNING") KillTimer(hwnd,2);
        refresh(); return 0;
    }
    if(message==WM_NOTIFY) {
        NMHDR* info=reinterpret_cast<NMHDR*>(lParam);
        if(info->code==NM_CLICK && (page==1 || page==4)) {
            HWND table=page==1 ? tables[0] : tables[1];
            if(info->hwndFrom==table) {
                int row=ListView_GetNextItem(table,-1,LVNI_SELECTED);
                if(row>=0) {
                    wchar_t value[512]; ListView_GetItemText(table,row,0,value,512); SetWindowTextW(fields[0],value);
                    if(page==1) for(int col=1;col<5;col++) { ListView_GetItemText(table,row,col,value,512); SetWindowTextW(fields[col],value); }
                    else run("SEARCH_INCIDENT|"+input(0)+"|");
                }
            }
        }
    }
    if(message==WM_DRAWITEM) {
        DRAWITEMSTRUCT* item=reinterpret_cast<DRAWITEMSTRUCT*>(lParam);
        bool selected=(item->itemID>=10 && item->itemID<17 && static_cast<int>(item->itemID)-10==page);
        HBRUSH brush=CreateSolidBrush(selected ? RGB(33,68,90) : surface);
        FillRect(item->hDC,&item->rcItem,brush); DeleteObject(brush);
        SetBkMode(item->hDC,TRANSPARENT); SetTextColor(item->hDC,selected ? accent : textColor);
        wchar_t caption[100]; GetWindowTextW(item->hwndItem,caption,100);
        RECT rect=item->rcItem; DrawTextW(item->hDC,caption,-1,&rect,DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        if(item->itemState & ODS_FOCUS) DrawFocusRect(item->hDC,&rect);
        return TRUE;
    }
    if(message==WM_CTLCOLORSTATIC || message==WM_CTLCOLOREDIT || message==WM_CTLCOLORLISTBOX) {
        HDC dc=reinterpret_cast<HDC>(wParam);
        SetTextColor(dc,reinterpret_cast<HWND>(lParam)==messageLabel && lastError ? RGB(255,124,137) : textColor);
        bool edit=message!=WM_CTLCOLORSTATIC;
        SetBkColor(dc,edit ? surface : background);
        return reinterpret_cast<LRESULT>(edit ? surfaceBrush : backgroundBrush);
    }
    if(message==WM_ERASEBKGND) { RECT r; GetClientRect(hwnd,&r); FillRect(reinterpret_cast<HDC>(wParam),&r,backgroundBrush); return 1; }
    if(message==WM_DESTROY) { KillTimer(hwnd,1); KillTimer(hwnd,2); PostQuitMessage(0); return 0; }
    return DefWindowProcW(hwnd,message,wParam,lParam);
}

// Runs only with --self-test. Exercises the actual native controls in an isolated
// process; it is not a replacement simulation or a production data store.
int nativeControlTests() {
    std::ofstream log("build/native_gui_test.txt");
    int failures=0;
    #define CHECK_GUI(condition, name) do { if(condition) log<<"PASS: "<<name<<"\n"; else { log<<"FAIL: "<<name<<"\n"; failures++; } } while(false)
    #define CLICK_GUI(id) SendMessageW(GetDlgItem(windowHandle,id),BM_CLICK,0,0)
    CHECK_GUI(readableResponse("OK|DEVICES|3|Lab-PC-01|10.0.0.3|Desktop|Healthy")=="Device #3: Lab-PC-01 (10.0.0.3) - Desktop - Status: Healthy","readable device record");
    CHECK_GUI(readableResponse("OK|MONITOR|EMPTY")=="No registered devices to monitor.","readable empty monitoring state");
    CHECK_GUI(readableResponse("OK|MONITOR|STOPPED").find("has not started")!=std::string::npos,"readable stopped monitoring state");
    CHECK_GUI(readableResponse("OK|INCIDENT|EMPTY")=="No incidents recorded yet.","readable empty incident state");
    CHECK_GUI(readableResponse("OK|INCIDENT|1|3|Simulated malware|HIGH|Resolved|Description").find("Incident #1 - Device #3:")==0,"readable incident record");
    CHECK_GUI(readableResponse("OK|NEIGHBORS|1|3")=="Connected device IDs: 1, 3.","readable neighbor IDs");
    CHECK_GUI(readableResponse("OK|NEIGHBORS").find("No actively connected") == 0,"readable empty neighbor list");
    CHECK_GUI(readableResponse("OK|CONNECTIONS|1|2|ACTIVE").find("1 configured connection") == 0,"readable connection summary");
    CHECK_GUI(readableResponse("OK|YES","DEVICE_EXISTS|3|")=="Device ID 3 exists.","readable existence response");
    CHECK_GUI(readableResponse("OK|NO","CHECK_CONNECTION|1|2|").find("do not have an active connection")!=std::string::npos,"readable connection check");
    CHECK_GUI(readableResponse("OK|DEQUEUED|1|3|Simulated event|LOW|Description").find("Removed oldest alert #1 for device #3")==0,"readable dequeued alert");
    CHECK_GUI(readableResponse("OK|POPPED|1|Changed investigation status|Open|Resolved|YES").find("incident itself is unchanged")!=std::string::npos,"readable popped action");
    CHECK_GUI(readableResponse("ERROR|Invalid command. Use HELP|.").find('|')==std::string::npos,"error text hides protocol delimiters");
    for(int p=0;p<7;p++) {
        CLICK_GUI(10+p);
        CHECK_GUI(page==p,"native navigation");
        if(tables[0]) { RECT r; GetClientRect(tables[0],&r); CHECK_GUI(r.bottom>75,"visible table area"); }
    }
    CLICK_GUI(11);
    CLICK_GUI(112); CHECK_GUI(lastError,"empty device deletion error");
    setField(0,"1"); setField(1,"Gateway"); setField(2,"10.0.0.1");
    CLICK_GUI(110); CHECK_GUI(!lastError && app.devices.exists(1),"Add Device control");
    CLICK_GUI(110); CHECK_GUI(lastError,"duplicate ID feedback");
    setField(0,"2"); setField(1,"Workstation"); setField(2,"10.0.0.2"); CLICK_GUI(110);
    CHECK_GUI(ListView_GetItemCount(tables[0])==2,"device table refresh");
    CLICK_GUI(113); CHECK_GUI(!lastError && input(1)=="Workstation","search fills form");
    wchar_t displayedText[2048];
    GetWindowTextW(messageLabel,displayedText,2048);
    CHECK_GUI(std::wstring(displayedText).find(L"Device #2")!=std::wstring::npos && std::wstring(displayedText).find(L'|')==std::wstring::npos,"device search displays readable text without changing raw form data");
    setField(1,"Renamed"); CLICK_GUI(111); CHECK_GUI(app.devices.search(2)->device.name=="Renamed","update control");
    CLICK_GUI(114); CHECK_GUI(!lastError,"exists control"); CLICK_GUI(117);
    CLICK_GUI(12); setField(0,"1"); setField(1,"2");
    CLICK_GUI(120); CHECK_GUI(!lastError && ListView_GetItemCount(tables[0])==1,"Connect and edge table");
    CLICK_GUI(122); CHECK_GUI(!lastError,"Check connection control");
    CLICK_GUI(123); CHECK_GUI(!lastError,"Neighbors control"); CLICK_GUI(124); CLICK_GUI(126);
    CLICK_GUI(125); CHECK_GUI(app.devices.search(2)->device.status=="Infected","propagation control");
    CLICK_GUI(11); setField(0,"1"); CLICK_GUI(115);
    CHECK_GUI(app.execute("CHECK_CONNECTION|1|2|")=="OK|NO","isolation blocks communication");
    CLICK_GUI(116); CHECK_GUI(app.execute("CHECK_CONNECTION|1|2|")=="OK|YES","recovery restores configured edge");
    setField(0,"2"); CLICK_GUI(116);
    CLICK_GUI(12); setField(0,"1"); setField(1,"2"); CLICK_GUI(121);
    CHECK_GUI(app.execute("CHECK_CONNECTION|1|2|")=="OK|NO","Disconnect control"); CLICK_GUI(120);
    CLICK_GUI(13); app.execute("START_MONITORING|"); CLICK_GUI(131); CLICK_GUI(132);
    GetWindowTextW(detailLabel,displayedText,2048);
    CHECK_GUI(std::wstring(displayedText).find(L"Current device #")!=std::wstring::npos && std::wstring(displayedText).find(L'|')==std::wstring::npos,"monitoring detail label is readable");
    CHECK_GUI(app.monitoring.currentId()==2,"monitoring controls and circular order");
    setField(0,"1"); CLICK_GUI(133); CHECK_GUI(app.alerts.count()==1,"Generate Alert control");
    CLICK_GUI(134); CHECK_GUI(app.alerts.count()==0,"Dequeue control");
    CLICK_GUI(133); CLICK_GUI(135);
    SendMessageW(fields[2],CB_SETCURSEL,3,0); CLICK_GUI(133);
    CLICK_GUI(14); CLICK_GUI(140);
    CHECK_GUI(app.alerts.count()==0 && app.priority.count()==2,"Prioritize control");
    CLICK_GUI(141); CHECK_GUI(app.incidents.last()->incident.severity=="CRITICAL","Investigate highest priority");
    CLICK_GUI(141); CLICK_GUI(142); CHECK_GUI(input(0)=="1","Previous incident control");
    CLICK_GUI(143); CHECK_GUI(input(0)=="2","Next incident control");
    setField(0,"1"); CLICK_GUI(144); CHECK_GUI(!lastError,"incident search control");
    GetWindowTextW(detailLabel,displayedText,2048);
    CHECK_GUI(std::wstring(displayedText).find(L"Incident #1")!=std::wstring::npos && std::wstring(displayedText).find(L'|')==std::wstring::npos,"incident detail label is readable");
    CLICK_GUI(145); CHECK_GUI(app.incidents.search(1)->incident.status=="Resolved","Set Status control");
    CLICK_GUI(146); CHECK_GUI(app.incidents.search(1)->incident.status=="Investigating","Undo control");
    CLICK_GUI(147); CHECK_GUI(!lastError,"Pop Log control"); CLICK_GUI(148);
    CLICK_GUI(15); CLICK_GUI(150); CHECK_GUI(ListView_GetItemCount(tables[0])>10,"Reports control and real rows");
    CLICK_GUI(10); CLICK_GUI(101); CHECK_GUI(ListView_GetItemCount(tables[0])==2,"Dashboard recent incidents");
    simulationInterval=35;
    CLICK_GUI(100); CHECK_GUI(page==6 && app.simulation.locked(),"Run Full Simulation control");
    CLICK_GUI(161); std::string paused=app.simulation.status();
    CHECK_GUI(paused.find("|PAUSED|")!=std::string::npos,"Pause control");
    CLICK_GUI(160);
    DWORD deadline=GetTickCount()+4000;
    bool infected=false,isolated=false;
    while(app.simulation.locked() && GetTickCount()<deadline) {
        MSG event;
        while(PeekMessageW(&event,nullptr,0,0,PM_REMOVE)) { TranslateMessage(&event); DispatchMessageW(&event); }
        if(app.devices.search(1)->device.status=="Infected") infected=true;
        if(app.devices.search(1)->device.status=="Isolated") isolated=true;
        Sleep(5);
    }
    CHECK_GUI(infected && isolated && app.devices.search(1)->device.status=="Healthy","Windows timer progressive infection/isolation/recovery");
    CHECK_GUI(app.simulation.status().find("|COMPLETE|")!=std::string::npos,"native timer completes demonstration");
    CLICK_GUI(162); CHECK_GUI(!app.simulation.locked(),"Reset control");
    monitoringInterval=25;
    CLICK_GUI(13); CLICK_GUI(130);
    CHECK_GUI(page==2 && app.automatic.running(),"Start Monitoring begins continuous mode and opens the live graph");
    deadline=GetTickCount()+7000; infected=false; isolated=false;
    while(app.automatic.resolvedCount()<2 && GetTickCount()<deadline) {
        MSG event;
        while(PeekMessageW(&event,nullptr,0,0,PM_REMOVE)) { TranslateMessage(&event); DispatchMessageW(&event); }
        for(Node* node=app.devices.first();node!=nullptr;node=node->next) {
            if(node->device.status=="Infected") infected=true;
            if(node->device.status=="Isolated") isolated=true;
        }
        Sleep(5);
    }
    CHECK_GUI(infected && isolated && app.automatic.resolvedCount()>=2,"continuous timer repeats automatic infection, containment and recovery");
    CHECK_GUI(ListView_GetItemCount(tables[1])>5 && ListView_GetItemCount(tables[2])>=2,"live activity and resolved incidents appear beside the graph");
    CLICK_GUI(171); unsigned long long pausedTicks=app.automatic.tickCount();
    for(int i=0;i<10;i++) {
        MSG event; while(PeekMessageW(&event,nullptr,0,0,PM_REMOVE)) { TranslateMessage(&event); DispatchMessageW(&event); }
        Sleep(5);
    }
    CHECK_GUI(!app.automatic.running() && app.automatic.tickCount()==pausedTicks,"Pause Monitoring freezes event generation and response");
    CLICK_GUI(170); CHECK_GUI(app.automatic.running(),"network Start Monitoring resumes");
    CLICK_GUI(10); unsigned long long beforeNavigation=app.automatic.tickCount();
    deadline=GetTickCount()+200;
    while(GetTickCount()<deadline) {
        MSG event; while(PeekMessageW(&event,nullptr,0,0,PM_REMOVE)) { TranslateMessage(&event); DispatchMessageW(&event); }
        Sleep(5);
    }
    CHECK_GUI(app.automatic.tickCount()>beforeNavigation,"monitoring continues across navigation");
    CLICK_GUI(13); CLICK_GUI(171); CHECK_GUI(!app.automatic.running(),"monitoring page Pause control");
    CLICK_GUI(130); CLICK_GUI(172);
    CHECK_GUI(!app.automatic.locked() && app.execute("CHECK_CONNECTION|1|2|")=="OK|YES","Stop Monitoring restores baseline and keeps original edges");
    CLICK_GUI(13); CLICK_GUI(172); CHECK_GUI(!lastError,"monitoring page Stop is safe when already stopped");
    CLICK_GUI(11); setField(0,"1"); CLICK_GUI(112);
    CHECK_GUI(!app.devices.exists(1) && app.monitoring.currentId()==2,"Delete updates list, graph and cycle");
    log<<(failures==0 ? "ALL NATIVE GUI CHECKS PASSED" : "NATIVE GUI CHECKS FAILED")<<"\n";
    #undef CHECK_GUI
    #undef CLICK_GUI
    return failures==0 ? 0 : 1;
}

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR,int show) {
    INITCOMMONCONTROLSEX common={sizeof(common),ICC_LISTVIEW_CLASSES}; InitCommonControlsEx(&common);
    backgroundBrush=CreateSolidBrush(background); surfaceBrush=CreateSolidBrush(surface);
    normalFont=CreateFontW(-16,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
    titleFont=CreateFontW(-24,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
    WNDCLASSW cls={}; cls.hInstance=instance; cls.lpfnWndProc=WindowProc; cls.lpszClassName=L"CyberShieldNative";
    cls.hCursor=LoadCursor(nullptr,IDC_ARROW); cls.hbrBackground=backgroundBrush; RegisterClassW(&cls);
    cls.lpfnWndProc=GraphProc; cls.lpszClassName=L"CyberShieldGraph"; RegisterClassW(&cls);
    int width=GetSystemMetrics(SM_CXSCREEN)-50;
    int height=GetSystemMetrics(SM_CYSCREEN)-70;
    if(width>1180) width=1180;
    if(height>780) height=780;
    windowHandle=CreateWindowExW(0,L"CyberShieldNative",L"CyberShield - C++ Security Simulator",WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,CW_USEDEFAULT,width,height,nullptr,nullptr,instance,nullptr);
    BOOL dark=TRUE; DwmSetWindowAttribute(windowHandle,20,&dark,sizeof(dark));
    headerLabel=CreateWindowW(L"STATIC",L"CYBERSHIELD  /  C++ NETWORK SECURITY SIMULATOR",WS_CHILD|WS_VISIBLE,24,15,1000,30,windowHandle,nullptr,instance,nullptr);
    SendMessageW(headerLabel,WM_SETFONT,reinterpret_cast<WPARAM>(titleFont),TRUE);
    messageLabel=CreateWindowW(L"STATIC",L"Ready. All activity is simulated. No Python or real network access.",WS_CHILD|WS_VISIBLE,24,51,1000,35,windowHandle,nullptr,instance,nullptr);
    SendMessageW(messageLabel,WM_SETFONT,reinterpret_cast<WPARAM>(normalFont),TRUE);
    for(int i=0;i<7;i++) {
        navigation[i]=CreateWindowW(L"BUTTON",pageNames[i],WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_OWNERDRAW,0,0,100,30,
            windowHandle,reinterpret_cast<HMENU>(static_cast<INT_PTR>(10+i)),instance,nullptr);
        SendMessageW(navigation[i],WM_SETFONT,reinterpret_cast<WPARAM>(normalFont),TRUE);
    }
    showPage(0); ShowWindow(windowHandle,show); UpdateWindow(windowHandle);
    if(std::wstring(GetCommandLineW()).find(L"--self-test")!=std::wstring::npos) {
        int result=nativeControlTests();
        DestroyWindow(windowHandle);
        DeleteObject(normalFont); DeleteObject(titleFont); DeleteObject(backgroundBrush); DeleteObject(surfaceBrush);
        return result;
    }
    MSG message;
    while(GetMessageW(&message,nullptr,0,0)>0) {
        if(!IsDialogMessageW(windowHandle,&message)) { TranslateMessage(&message); DispatchMessageW(&message); }
    }
    DeleteObject(normalFont); DeleteObject(titleFont); DeleteObject(backgroundBrush); DeleteObject(surfaceBrush);
    return static_cast<int>(message.wParam);
}
