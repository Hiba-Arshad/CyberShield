# CyberShield cleanup verification - 14 December 2026

## Actual results

- Built the GUI with the exact compiler and arguments from .vscode/tasks.json:
  G++ 15.2.0, C++11, -Wall -Wextra -pedantic, static linking and Win32 libraries.
  Final build succeeded without compiler diagnostics.
- core_tests.exe: all four test groups passed, exit code 0.
- continuous_tests.exe: all four test groups passed, exit code 0.
- CyberShield_Auto.exe --self-test: all 72 checks passed, exit code 0.
  The log is generated at build/native_gui_test.txt.
- All retained backend files match the external pre-cleanup backup byte for byte.
  Application.h response strings and data structure implementations are unchanged.

## Coverage

Core tests cover empty structures, invalid input, duplicate and missing IDs,
singly linked head/tail/only-node deletion, circular traversal and deletion,
graph propagation and preserved isolation/recovery edges, FIFO order, severity
priority with stable ties, doubly linked incident navigation/search, stack undo
and pop, repeated Full Demonstration runs, pause/reset and reports.

Continuous tests cover prerequisites, mode exclusion, mutation locks, thresholds,
actual queue and incident changes, infection/isolation/recovery, severity order,
safe Stop at every phase, preserved unrelated alerts, repeated cycles and ID limits.

The native self-test uses real Win32 controls in its own process. It verifies
navigation and action buttons, form/table updates, manual and automatic workflows,
Full Demonstration and continuous monitoring timers. Added presentation checks
verify readable device, monitoring, incident, connection and action messages,
including actual search/detail controls, while raw response parsing is retained.

## Build cleanup and running session

The first standard GUI build failed because an existing session locked its output
executable. A fresh alternate output compiled and passed 72 checks. The old build
folder was then moved into locked_build_remnant inside the external backup,
preserving the running session. A new build folder was created; the exact normal
GUI build, both C++ suites and the normal executable's self-test then passed.
The locked old executable was moved rather than deleted.

The full external backup is:
D:\SEMESTER 3\DATA STRUCTURES THEORY\CyberShield_cleanup_backup_20261214_153005

## Reproduce and limits

Use the build/test commands in README.md and the supplied VS Code tasks. Create
build/ first. Close a session before replacing its executable; records are held
only in memory. Tests use separate sample records and do not alter an open session.
No new manual visual review at every display size or memory-exhaustion test was
performed. This project simulates cybersecurity activity and accesses no networks.
