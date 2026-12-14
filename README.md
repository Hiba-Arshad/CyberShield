# CyberShield - Native C++ GUI

CyberShield is now a C++-only Windows desktop simulation of network security
monitoring and incident investigation. The interface uses Win32 controls, GDI
network drawing and Windows timers. The application runs as one executable.
There is no Python, Qt, subprocess, database or third-party runtime dependency.
No real network scanning, attacks or device-control operations are performed.

## What changed

Hashing was removed at the user's request. Device and incident searches now walk
through their owning linked lists. Duplicate IDs are still rejected. Searches are
O(n), which is acceptable for this small semester demonstration. The old hash-table
incident limit of 211 no longer applies; memory and the integer ID range are the
remaining limits. The graph still supports at most 50 registered devices.

The existing C++ structures and operations were reused. Application.h exposes the
same validated operations as direct C++ function calls. The GUI does not start a
backend process. backend/main.cpp is only an optional console adapter for tests.

A complete pre-cleanup backup is stored outside this project folder. Legacy Python files and obsolete build outputs are excluded from the active project. The original proposal and handwritten linked-list PDFs remain unchanged.

## Compile and run in VS Code

Open this folder in VS Code. In the integrated PowerShell terminal:

```powershell
Set-Location -LiteralPath 'D:\SEMESTER 3\DATA STRUCTURES THEORY\project'
New-Item -ItemType Directory -Force -Path build | Out-Null
& 'C:\msys64\ucrt64\bin\g++.exe' -std=c++11 -Wall -Wextra -pedantic -static -municode -mwindows gui/main.cpp -o build/CyberShield_Auto.exe -lcomctl32 -lgdi32 -luser32 -luxtheme -ldwmapi
if ($LASTEXITCODE -ne 0) { throw 'C++ GUI build failed.' }
& '.\build\CyberShield_Auto.exe'
```

Close the native CyberShield window before rebuilding its executable: Windows locks
running executables. Data is held only in that process's memory, so closing ends
the session.

VS Code shortcuts: Ctrl+Shift+B builds the native GUI. Use Terminal > Run Task >
Run CyberShield C++ GUI to build and launch. No Python interpreter is required.
The supplied tasks use this computer's G++ path; update it if moving to another PC.
The Windows libraries above are standard OS GUI libraries, not Qt or third-party
network libraries. G++ 15.2.0 was used for verification.

## Project structure

```text
backend/
  Application.h          Existing application state and validated command dispatch
  DeviceList.h           Manual singly linked device list
  IncidentList.h         Manual doubly linked incident history
  MonitoringList.h       Manual circular monitoring list
  NetworkGraph.h         Adjacency matrix and simulated propagation
  AlertQueue.h           Incoming FIFO alerts
  AlertPriorityQueue.h   Stable severity-sorted alerts
  ActionStack.h          Investigation action stack
  FullSimulation.h       Demonstration stages and detection/response rules
  ContinuousMonitoring.h Continuous simulated detection and response
  Summaries.h            Dashboard/report calculations
  main.cpp               Optional console test adapter

gui/main.cpp             Win32 window, controls, GDI canvas and timer handling
tests/core_tests.cpp      C++ regression tests
tests/continuous_tests.cpp Continuous monitoring regression tests
.vscode/tasks.json       Native build/run/test tasks
docs/                    Viva guide, operation reference and test report
build/                   CyberShield_Auto.exe, test executables and GUI test log
```

For a C++-only submission include backend/, gui/, tests/, docs/, .vscode/, README.md
and the reference PDFs if required. build/ is generated when compiling and testing.

## Seven data structures

| Structure | Implementation | Purpose |
| --- | --- | --- |
| Singly linked list | Device nodes, head and next | Device storage, traversal, deletion and linear ID search |
| Doubly linked list | Incident nodes, next and previous | Incident storage, linear search and forward/backward navigation |
| Circular linked list | Device-ID nodes, last links to head | Repeating monitoring cycle |
| Graph | 50-by-50 adjacency matrix and ID-to-slot array | Network connections and one-hop propagation |
| Queue | Linked nodes with front and rear | Incoming alerts in arrival order |
| Priority queue | Manually sorted linked nodes | CRITICAL, HIGH, MEDIUM, LOW processing with stable ties |
| Stack | Linked nodes with top | Investigation action history, Pop and applicable Undo |

No STL container replaces a required data structure. Strings and fixed arrays are
used for ordinary fields, matrix storage and GUI rendering. Hashing is not used in
the active backend or GUI.

## Screens and workflow

- Dashboard: current totals, simulated network status, five recent incidents and
  Run Full Simulation. Counts and status rules remain in C++.
- Devices: add, update, delete, search, existence check, isolation and recovery.
  Enter a positive ID. Selecting a row fills the form. Updates keep the same ID.
- Network: enter source/target IDs, connect/disconnect, check direct active
  connectivity, list active neighbors/edges, and simulate one-hop propagation.
  The GDI diagram shows Healthy/other states green, Infected red and Isolated gray.
  Dashed lines are configured edges blocked by isolation.
- Monitoring: Start Monitoring now starts the continuous automated simulation and opens the live Network screen. Stop returns to manual controls. Next advances around the
  circular list. Generate adds a simulated alert to the FIFO; Dequeue removes the
  oldest. Severity is selected from a dropdown.
- Investigations: left table is priority alerts, upper right is incident history,
  lower right is action history. Prioritize transfers incoming alerts; Investigate
  consumes the highest-priority alert. Search/Previous/Next select incidents.
  Set Status records the previous value for Undo. Pop Log discards an entry without
  reversing its change. Creation and demo-response log entries are not undoable.
- Reports: device details, incident counts, alert severity totals, isolated devices
  and current monitoring/check results.
- Demonstration: Start/Resume, Pause and Reset control the existing simulation.
  Windows WM_TIMER requests one step every 1.8 seconds. C++ selects an actual
  connected Healthy device, detects three simulated failed logins, queues and
  prioritizes a CRITICAL alert, infects/propagates, isolates, records and recovers.

The native controls call Application::execute directly in the same C++ process.
The compact text format is reused internally to avoid rewriting working validation;
it is no longer a Python-to-C++ communication channel. Field parsing in the GUI
formats presentation only. All detection, prioritization and response rules remain
in the existing C++ classes.

## Integration and limits

Adding/deleting devices updates the device list, graph and monitoring cycle.
Isolation blocks communication while preserving configured edges. Recovery sets
Healthy and restores use of edges when both endpoints are non-isolated; removed
edges are not recreated. History retains copied device IDs after device deletion.
No device pointers are stored in old incidents or alerts.

Demo prerequisites are at least two connected devices and every registered device
Healthy. Other mutations are locked while running or paused. Reset removes only
the demo-owned pending alert and restores the Healthy baseline. A recorded demo
incident remains with an explicit reset explanation. Completed runs remain in
history. Repeated runs receive distinct IDs. The final completion text is:
Threat Detected, Contained and Resolved Successfully.

IDs are positive integers up to 2147483647. Text validation, valid IPv4 addresses,
control-character restrictions and stable severity ties are retained. Data remains
session-only; there is no persistence, live network access, redo or arbitrary Undo.

## Testing (C++ only)

```powershell
& 'C:\msys64\ucrt64\bin\g++.exe' -std=c++11 -Wall -Wextra -pedantic -static tests/core_tests.cpp -o build/core_tests.exe
& '.\build\core_tests.exe'

$test = Start-Process -FilePath '.\build\CyberShield_Auto.exe' -ArgumentList '--self-test' -Wait -PassThru
Get-Content build/native_gui_test.txt
if ($test.ExitCode -ne 0) { throw 'Native GUI tests failed.' }
```

The GUI self-test uses a separate process and real Win32 controls with test-only
sample records. It exercises all action buttons, navigation, table updates,
validation messages, isolation/recovery and an accelerated real Windows timer.
Normal runs do not load sample devices. See docs/testing_report.md for results and
docs/viva_notes.md for the student explanation.

## Continuous automatic monitoring

Launch **build/CyberShield_Auto.exe**. Open windows do not acquire rebuilt code automatically or share their in-memory records.

1. Register Healthy devices, for example IDs 1, 2 and 3.
2. Connect 1--2 and 2--3 in Network.
3. Open Monitoring and click **Start Monitoring**, or use the same button in Network.
4. Watch Network: the left graph displays actual states; the right shows edges,
   recent simulated activity and recent incident statuses.
5. Leave it running: detection, investigation, isolation and recovery repeat without
   Generate/Investigate/Isolate/Recover clicks.

The Windows timer requests one C++ observation every 1.8 seconds. Each observation
advances the real circular list. Two normal observations precede a supported threat
scenario. The repeatable event generator alternates brute-force login activity
(3 failures => CRITICAL) and simulated malware activity (2 matching suspicious-file
events => HIGH). Sub-threshold events do not create alerts. The first response
normally completes after about 22 seconds; later cycles continue automatically.
These are simulated inputs, not real traffic or claims about registered IPs.

Detection marks a device Infected and enqueues its alert. Later ticks transfer
FIFO alerts into the priority queue and investigate highest severity first, keeping
stable ties. C++ records an incident, simulates one-hop propagation, isolates affected
devices, holds them during simulated cleanup, restores Healthy, and resolves the
incident. The action stack records the response. Every phase updates the actual
structures and is visible before the next observation.

**Pause Monitoring** freezes the phase. **Start Monitoring** resumes it. **Stop
Monitoring** stops playback, restores automatic device changes to the required
Healthy baseline, removes an unprocessed simulation-owned alert, and preserves
unrelated pending alerts and all history. A partial incident is retained with an
explicit monitoring-stopped explanation and is not counted as a normally completed
response. Containment and Stop never erase configured edges. Starting again resets
the observation session counters while preserving history and unique IDs.

At least one connection and all registered devices Healthy are required at Start.
Manual mutations are locked while running/paused; Stop releases the lock. Existing
queued alerts are handled in severity order first. Alerts for deleted devices are
recorded and closed without modifying a different live device. Continuous mode and
Full Demonstration cannot run together. Monitoring continues across navigation.

Reports include state, timer ticks, latest activity and automatically resolved
count. The activity feed keeps the latest 30 rows. No real scanning, login attacks,
malware removal or external network access is performed.

```powershell
& 'C:\msys64\ucrt64\bin\g++.exe' -std=c++11 -Wall -Wextra -pedantic -static tests/continuous_tests.cpp -o build/continuous_tests.exe
& '.\build\continuous_tests.exe'
```



