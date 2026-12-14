# CyberShield: Viva Guide

## Opening explanation

CyberShield is a desktop simulation of network security monitoring and incident
management. C++ creates the native Win32 interface and owns all device records,
connections, monitoring order, alerts, incidents and investigation actions. We
implemented seven data structures manually. Hashing was removed by request. The application does not scan or
attack real networks.

## 1. Singly linked list: devices

File: `backend/DeviceList.h`.

A node contains a Device record and a next pointer. The head pointer stores the
address of the first node. nullptr means there are no nodes.

To add, we allocate a node with new, point its next to the old head, and move head
to the new node. This is why newly added devices appear first. To delete, we walk
with temp and previous, reconnect the list, then delete the
node. For the first node, head must move. For the last node, previous->next becomes
nullptr. Deleting the only node leaves head equal to nullptr.

Insertion at the head is O(1), excluding lookup. Traversal and deletion by ID are
O(n). ID searches traverse nodes in O(n); the list owns the records.

**Viva answer:** "The singly linked list stores devices. Each node points to the
next device. I use head, temp and previous to insert, traverse and delete safely."

## 2. Doubly linked list: incident history

File: `backend/IncidentList.h`.

Each node contains an Incident, next and previous. We keep head, tail and current.
A new incident is appended at tail and becomes current. The first node has no
previous; the last has no next. Previous and Next move the current pointer by one
link. Navigation stops at the ends, preserving current if a move is impossible.

Appending with tail and moving one step are O(1). Displaying all history is O(n).
Search traverses the incident list in O(n). Incident deletion is not a GUI feature;
the destructor frees all nodes on shutdown.

**Viva answer:** "A doubly linked list lets us move backward and forward through
incidents because each node has both next and previous pointers."

## 3. Circular linked list: monitoring

File: `backend/MonitoringList.h`.

Monitoring nodes store registered device IDs and next pointers. The last node's
next points to head instead of nullptr. A single node points to itself. We use a
do-while traversal to visit each node once and stop when we return to head.

Start sets current to head; Next follows current->next. After the last node it
automatically returns to the first. Deleting current selects its successor.
Deleting the only node clears head and current. New devices join at the end in
registration order. Details are read from the original device record by ID.

Next is O(1). Adding/removing a node is O(n) in this implementation. Monitoring is
manually stepped, not an automatic timer or real network scan.

**Viva answer:** "The circular list gives a repeating monitoring order. There is
no nullptr at its end, so we must stop traversal when we return to head."

## 4. Graph: network connections

File: `backend/NetworkGraph.h`.

Devices are vertices. An undirected connection is an edge. A 50-by-50 Boolean
adjacency matrix stores edges. A separate array maps device IDs to matrix slots;
an ID such as 212 is not used directly as an array subscript.

Connecting A and B sets matrix[a][b] and matrix[b][a]. We reject missing devices,
self-connections and duplicate edges. Deleting a device clears its row and column.
The graph is symmetric because connections work in both directions.

Propagation checks one matrix row and marks the source and immediate active
neighbors Infected. It is exactly one step, not breadth-first search of the whole
connected component. There is no recursive traversal, so cycles cannot cause an
infinite loop. Isolation blocks use of edges without erasing them. Recovery sets
Healthy; an edge is active again only when both endpoints are non-isolated.

The matrix uses O(V squared) space. Direct matrix access is O(1), but this simple
implementation first scans up to V slots to find device IDs. Listing neighbors
is O(V); listing all edges is O(V squared), excluding device hash probe costs.

**Viva answer:** "The graph models device connections. Isolation changes whether
an edge can be used, not whether the configured edge exists."

## 5. Queue: incoming alerts

File: `backend/AlertQueue.h`.

Each queue node contains Alert ID, Device ID, incident type, severity, description
and next. front points to the oldest alert, rear to the newest. Enqueue attaches
at rear. Dequeue removes front. If the last node is removed, both pointers become
nullptr. New alerts receive sequential IDs in C++ after validation succeeds.

Enqueue/dequeue are O(1). Display is O(n). Severity does not affect FIFO order.

**Viva answer:** "The incoming queue follows FIFO: first in, first out. A low
severity alert can leave before a newer critical alert in this queue."

## 6. Priority queue: severity order

File: `backend/AlertPriorityQueue.h`.

This is a manually sorted singly linked chain of alerts. Severity ranks are
Critical 4, High 3, Medium 2 and Low 1. Insertion walks past all greater or equal
ranks before linking the new node. Equal severities keep their arrival order.
The first node always holds the next alert to investigate.

Prioritize moves records out of the FIFO into this structure; it does not copy
them into both. Investigate removes its first node and creates a new incident.
Insertion is O(n); removing the highest-priority alert is O(1).

**Viva answer:** "The priority queue processes severity first, while the normal
queue processes arrival time first. We implement the sorting ourselves."

## 7. Stack: investigation actions

File: `backend/ActionStack.h`.

Each node holds an action and next. top points to the most recent action. Push
links a new node before top. Pop removes top. Both operations are O(1); display
is O(n). This is LIFO: last in, first out.

Creating an incident pushes a non-undoable creation entry. Changing investigation
status pushes the previous and new statuses. Undo checks the top action and
restores its old status only if the incident still has the recorded new status.
Then it pops the action. A failed undo leaves the stack unchanged.

Pop Latest Log Entry only discards the log; it does not reverse the change.
Creation cannot be undone, and there is no redo feature. Undo is global across
incidents, not restricted to the incident currently selected in the interface.

**Viva answer:** "The stack keeps the latest investigation action at top. Undo
uses the saved old status; Pop only removes the history entry."

## C++ GUI and ownership

Win32 creates the window, forms, buttons and tables. GDI draws the network using
actual graph snapshots. WM_COMMAND routes button events to Application::execute
inside the same process. WM_TIMER requests the next demonstration stage. There
is no Python, subprocess or IPC in the native application.

The existing command strings are reused internally to keep validation centralized;
they are ordinary C++ function arguments and return values. Owning list nodes store
records. Graph and monitoring use device IDs. Historical alerts/incidents keep
copied details instead of dangling device pointers. Destructors release nodes.

Hashing was removed. Searches now walk from head using temp = temp->next until
an ID matches or temp is nullptr. Duplicate checking uses that same traversal.
This is O(n), simpler to explain, and suitable for at most 50 devices. Incident
history no longer has the former hash table's 211-entry limit.

## Suggested demonstration

1. Add devices 1, 2 and 3 and show their singly linked list records.
2. Search, update and delete one; confirm the other IDs still work after list relinking.
3. Connect devices, isolate one, verify blocked dashed edges, and recover it.
4. Start monitoring and step through a complete circular cycle.
5. Generate LOW, CRITICAL, HIGH and CRITICAL alerts. Show FIFO, then prioritize.
6. Investigate and show that both critical alerts precede high and low.
7. Navigate incidents, search, change a status, and undo it.
8. Show dashboard/report totals and explain they are computed in C++.

## Honest limitations

This is a session-only simulation: 50 devices, incident history limited by memory/ID range, manual monitoring,
one-step propagation, and mutually exclusive Healthy/Infected/Isolated statuses
(other descriptive status text remains supported). No real network scanning,
attacks, database, persistence, background detection, redo or arbitrary undo is
implemented. Queue/history growth is limited by available memory. Never describe
the dashboard as proof that a real network is secure.

## Automated demonstration explanation

FullSimulation.h holds a simple stage counter and failed-login counter. The Win32
window requests the next step using a Windows timer. C++ chooses the target from actual
connected devices and detects brute force when three simulated failures reach its
threshold. No socket or real login request is used.

The alert visits the existing FIFO and manual priority queue. Actual graph neighbors
are infected and then isolated, preserving configured edges. The existing incident
list and action stack record investigation and response. Recovery updates
actual device statuses; the backend marks the incident Resolved at completion.

Pause preserves the current stage. Reset restores the Healthy baseline and removes
only the demo-owned pending alert. Previously recorded incidents remain as explicit
reset/completion history. Manual mutation is blocked during playback and pause so
the controller cannot lose its target or accidentally alter unrelated work.

**Viva answer:** "The Windows timer controls when the next step is displayed. Our C++
controller decides what the step does and updates our actual data structures. The threshold is three failed
logins, and reset never clears unrelated alerts or graph connections."

## Continuous monitoring viva explanation

Start Monitoring now starts a repeating C++ event/response controller rather than
only moving a pointer once. A Windows timer requests an observation every 1.8
seconds. Every tick advances the circular linked list. The controller alternates
normal activity with two simulated scenarios: three failed logins trigger a
CRITICAL alert, and two suspicious-file events trigger a HIGH alert.

The incoming queue receives alerts, the priority queue orders them, the doubly
linked list stores investigations, and the stack records response actions. The
actual graph supports one-hop propagation; isolation blocks edges without deleting
them; recovery returns affected devices to Healthy. Reports and diagrams read the
same real C++ records. The activity feed is a bounded thirty-row fixed array.

Pause freezes the controller. Stop restores the Healthy baseline, preserves graph
connections and unrelated records, and marks a partial response explicitly as
stopped in retained history. Other mutations are locked while automation is active.
The original seven manual data structures remain; hashing has not been reintroduced.

Viva answer: "A company registers its simulated network once. Start Monitoring
continuously generates observations, detects our supported suspicious patterns,
prioritizes them and carries out simulated incident response. We demonstrate the
actual data-structure operations automatically, but do not claim real network
monitoring or the ability to resolve every type of attack."
