# CyberShield

CyberShield is a Windows desktop application that demonstrates network security
monitoring and incident response using seven manually implemented data structures
in C++. Its native Win32 interface provides device management, network
visualization, continuous simulated monitoring, alert prioritization and
investigation history.

All security activity is simulated. CyberShield does not scan real networks,
attack devices or provide real-world network protection.

## Features

- Register, search, update and delete network devices.
- Configure connections and visualize device security states.
- Continuously simulate suspicious activity, detect defined patterns, prioritize
  alerts, isolate affected devices and recover them automatically.
- Pause, resume and stop monitoring.
- Run a guided Full Demonstration with visible response stages.
- Investigate alerts, navigate incident history and undo applicable status changes.
- View dashboard totals, recent incidents, activity and reports.

## Technologies and architecture

- C++11 for the interface, application logic and data structures.
- Windows Win32 controls, GDI network drawing and Windows timers.
- MinGW-w64 G++ and Visual Studio Code build tasks.
- No third-party runtime dependencies.

The GUI calls `Application::execute` in the same process. Requests and responses
use an internal pipe-delimited format. The GUI formats responses for display;
validation, detection, severity assignment and response decisions belong to the
application layer. `backend/main.cpp` provides an optional console adapter.

## Data structures

| Structure | Implementation | Application |
| --- | --- | --- |
| Singly linked list | Nodes with a head and next pointers | Device records, ID search and duplicate checking |
| Doubly linked list | Nodes with next and previous pointers | Incident history and previous/next navigation |
| Circular linked list | Last node links to the head | Repeating device monitoring order |
| Graph | 50-by-50 adjacency matrix | Connections and one-hop threat propagation |
| Queue | Linked nodes with front and rear pointers | Incoming alerts in arrival order |
| Priority queue | Manually sorted linked nodes | Severity ordering with stable ties |
| Stack | Linked nodes with a top pointer | Investigation actions and applicable undo |

Device and incident searches traverse their owning lists in O(n). The graph
supports up to 50 devices. Required data structures use manual nodes, pointers
and arrays rather than STL containers.

## Project structure

```text
backend/
  Application.h           Application state, validation and command dispatch
  DeviceList.h            Singly linked device list
  IncidentList.h          Doubly linked incident history
  MonitoringList.h        Circular monitoring list
  NetworkGraph.h          Adjacency matrix and propagation
  AlertQueue.h            Incoming FIFO alerts
  AlertPriorityQueue.h    Severity-sorted alerts
  ActionStack.h           Investigation action stack
  FullSimulation.h        Guided demonstration controller
  ContinuousMonitoring.h  Continuous monitoring controller
  Summaries.h             Dashboard and report calculations
  main.cpp                Console adapter

gui/main.cpp              Win32 interface, graph drawing and timers
tests/core_tests.cpp       Core and integration tests
tests/continuous_tests.cpp Continuous monitoring tests
docs/                     Operation reference, viva guide and test report
.vscode/tasks.json        Build, run and test tasks
README.md                 Project guide
build/                    Generated executables and test log (ignored by Git)
```

## Build and run

Use Windows with MinGW-w64 G++ installed. The supplied VS Code tasks use
`C:\msys64\ucrt64\bin\g++.exe`; adjust the compiler path for your installation.
G++ 15.2.0 was used for verification.

Open the project folder in VS Code. From its PowerShell terminal, run:

```powershell
New-Item -ItemType Directory -Force -Path build | Out-Null
& 'C:\msys64\ucrt64\bin\g++.exe' -std=c++11 -Wall -Wextra -pedantic -static -municode -mwindows gui/main.cpp -o build/CyberShield_Auto.exe -lcomctl32 -lgdi32 -luser32 -luxtheme -ldwmapi
if ($LASTEXITCODE -ne 0) { throw 'C++ GUI build failed.' }
& '.\build\CyberShield_Auto.exe'
```

Alternatively, press **Ctrl+Shift+B** to build, or use **Terminal > Run Task >
Run CyberShield C++ GUI** to build and launch. Close a running application before
replacing its executable. Closing the application ends its in-memory session.

## Quick demonstration

1. Open **Devices** and register three devices with status `Healthy`:

   | ID | Name | IP address | Type |
   | --- | --- | --- | --- |
   | 1 | Office-PC | 192.168.1.10 | Desktop |
   | 2 | File-Server | 192.168.1.20 | Server |
   | 3 | Staff-Laptop | 192.168.1.30 | Laptop |

2. Open **Network** and connect devices 1 and 2, then 2 and 3.
3. Click **Start Monitoring** in Network or Monitoring.
4. Watch the graph, activity feed and incident records. Infected devices appear
   red, isolated devices gray and healthy devices green. Dashed edges indicate
   configured connections blocked by isolation.
5. Use **Pause Monitoring** to freeze progress, **Start Monitoring** to resume,
   and **Stop Monitoring** to return to manual operation.
6. Review **Dashboard**, **Investigations** and **Reports**.

For a single guided sequence, stop continuous monitoring and choose **Run Full
Simulation** from Dashboard. Use Start/Resume, Pause and Reset on the
Demonstration screen.

## Monitoring and response

A Windows timer requests an observation every 1.8 seconds. The C++ controller
advances the circular monitoring list and alternates normal activity with defined
simulated scenarios. Three failed logins trigger a CRITICAL brute-force alert;
two matching suspicious-file events trigger a HIGH malware alert. Events below
the threshold do not generate alerts.

Alerts enter the FIFO queue and transfer to the priority queue for processing in
CRITICAL, HIGH, MEDIUM, LOW order. Equal severities preserve arrival order.
Investigation creates an incident and records actions. The controller simulates
one-hop propagation, isolates affected devices, restores Healthy status and marks
the incident Resolved. Each phase updates the actual C++ records.

Isolation preserves configured graph edges. Recovery enables an edge when both
endpoints are non-isolated. Monitoring requires at least one connection and all
devices Healthy. Manual mutations are locked while automation is running or
paused. Continuous monitoring and Full Demonstration are mutually exclusive.
Stop restores automated device changes, removes an unprocessed simulation-owned
alert and retains unrelated alerts and history. Partial incidents are recorded
with an explicit stopped explanation.

## Manual operation

- **Devices:** select a row to fill the form; add, search, update, delete, check
  existence, isolate or recover. Updates retain the device ID.
- **Network:** connect/disconnect IDs, check active connections, list neighbors
  and simulate one-hop propagation.
- **Monitoring:** after stopping automation, use Next to traverse the circular
  list, Generate to enqueue an alert, and Dequeue to remove the oldest alert.
- **Investigations:** the priority table shows pending investigations, the incident
  table shows history, and the action table shows recorded responses. Prioritize
  transfers FIFO alerts; Investigate processes the highest-priority alert.
  Search/Previous/Next navigate incidents. Set Status records a reversible status
  change. Undo restores an applicable previous status; Pop Log discards an action
  entry without reversing its effect. Incident creation is not undoable.
- **Reports:** view device, incident and severity summaries, isolated devices and
  monitoring results.

## Testing

From the project root, build the GUI as above and run:

```powershell
New-Item -ItemType Directory -Force -Path build | Out-Null
& 'C:\msys64\ucrt64\bin\g++.exe' -std=c++11 -Wall -Wextra -pedantic -static tests/core_tests.cpp -o build/core_tests.exe
if ($LASTEXITCODE -ne 0) { throw 'Core test build failed.' }
& '.\build\core_tests.exe'
if ($LASTEXITCODE -ne 0) { throw 'Core tests failed.' }

& 'C:\msys64\ucrt64\bin\g++.exe' -std=c++11 -Wall -Wextra -pedantic -static tests/continuous_tests.cpp -o build/continuous_tests.exe
if ($LASTEXITCODE -ne 0) { throw 'Continuous test build failed.' }
& '.\build\continuous_tests.exe'
if ($LASTEXITCODE -ne 0) { throw 'Continuous tests failed.' }

$test = Start-Process -FilePath '.\build\CyberShield_Auto.exe' -ArgumentList '--self-test' -Wait -PassThru
Get-Content build/native_gui_test.txt
if ($test.ExitCode -ne 0) { throw 'GUI self-test failed.' }
```

The GUI self-test uses real Win32 controls in a separate process with sample
records. Normal application sessions start without sample data. Verified results:
four core test groups, four continuous monitoring groups and 72 GUI checks passed.
See [Testing Report](docs/testing_report.md), [Operation Reference](docs/communication_protocol.md)
and [Viva Guide](docs/viva_notes.md).

## Scope and limits

Records are stored in memory for the current session. Device IDs must be positive
integers, IP addresses valid IPv4 values, and required text nonblank. Historical
incidents retain copied device IDs after device deletion. Incident and queue growth
is limited by memory and the integer ID range. The activity feed retains 30 rows.
Propagation affects immediate neighbors. The application demonstrates defined
simulated threats; it does not inspect real traffic or provide persistent storage.
