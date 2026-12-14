# Native C++ operation reference

The Win32 executable calls Application::execute inside the same process. Its
pipe-delimited strings are a retained internal command format, not subprocess
communication. The optional backend/main.cpp console adapter exists for testing.
Neither Python nor a second process is required by the native GUI.

All requests end with a pipe. Responses start OK| or ERROR|. Device/incident IDs
are positive integers. Required device text and alert text use the existing
nonblank 100-byte limit, with no pipes, newlines or control characters.

## Device and graph operations

- ADD_DEVICE|id|name|ip|type|status| and UPDATE_DEVICE with the same fields.
- DELETE_DEVICE|id|, SEARCH_DEVICE|id|, DEVICE_EXISTS|id|, LIST_DEVICES|.
- ADD_CONNECTION|first|second|, REMOVE_CONNECTION|first|second|,
  CHECK_CONNECTION|first|second|, CONNECTED_DEVICES|id|, LIST_CONNECTIONS|.
- PROPAGATE_THREAT|id|, ISOLATE_DEVICE|id|, RECOVER_DEVICE|id|, GET_NETWORK|.

Device and incident searches use manual linked-list traversal, without hashing.
Device insertion/deletion coordinates the graph and monitoring cycle. Isolation
preserves configured edges; recovery restores eligibility to communicate.

## Monitoring and alert operations

- START_MONITORING|, NEXT_DEVICE|, CURRENT_MONITOR|.
- GENERATE_ALERT|deviceId|incidentType|severity|description|.
- LIST_ALERTS| and DEQUEUE_ALERT| use the incoming FIFO.
- PRIORITIZE_ALERTS| transfers to severity order; LIST_PRIORITY| displays it.
- INVESTIGATE_ALERT| processes the highest-priority alert and records an incident.

Severity values are LOW, MEDIUM, HIGH and CRITICAL. Ties are stable. Circular
monitoring wraps to the first device and handles deleted/current/only nodes.

## Investigation and summary operations

- LIST_INCIDENTS|, CURRENT_INCIDENT|, PREVIOUS_INCIDENT|, NEXT_INCIDENT|.
- SEARCH_INCIDENT|id|, SET_INCIDENT_STATUS|id|status|.
- LIST_ACTIONS|, POP_ACTION|, UNDO_ACTION|.
- GET_DASHBOARD|, GET_REPORTS|.

Status is Open, Investigating or Resolved. Undo applies only to matching reversible
status changes at the top of the stack. Pop removes a log entry without undoing it.
The incident list owns its records and is no longer capped at 211 entries.

## Demonstration operations

SIM_START|, SIM_STEP|, SIM_PAUSE|, SIM_RESET| and SIM_STATUS| return:

OK|SIMULATION|state|stage|targetId|failedLogins|threshold|explanation

State is READY, RUNNING, PAUSED or COMPLETE. The threshold is 3. C++ owns target
selection, severity, graph changes and history recording. The Win32 WM_TIMER event
requests a step every 1.8 seconds. Pause cancels the timer and freezes controller
progress. Reset restores baseline and removes only the owned pending alert.
Other mutations are blocked during active/paused demonstrations.

Stages: baseline, target selection, separate failed-login attempts, threshold,
severity assignment, FIFO enqueue, priority insertion/infection, propagation,
isolation, incident/action recording, recovery and completion. All diagrams and
tables display these actual C++ states.

## Continuous monitoring commands

AUTO_START| starts/resumes, AUTO_TICK| advances an observation/response phase,
AUTO_PAUSE| freezes it, AUTO_STOP| restores baseline and releases the edit lock,
AUTO_STATUS| reads state, and AUTO_EVENTS| reads the bounded activity feed.

State response:
OK|AUTOMONITOR|state|phase|tickCount|targetId|resolvedCount|explanation

State is STOPPED, RUNNING or PAUSED. AUTO_EVENTS returns OK|ACTIVITY followed by
tick/device/message triples, newest first, at most 30 rows. Reports stay valid
section/item/value triples and include continuous-state metrics.

The Start Monitoring buttons send AUTO_START and start Windows timer 2 at 1.8
seconds. Pause and Stop cancel that timer; backend guards also prevent progress
while paused/stopped. Late posted timer messages cannot advance a frozen controller.
Full Demonstration and continuous mode are mutually exclusive.

The original START_MONITORING and NEXT_DEVICE commands remain manual list primitives
used by regression tests and the manual Next control after automation stops. All
observation, detection, severity and response logic stays in C++; the GUI only
requests ticks and displays graph snapshots, activity and actual records.
