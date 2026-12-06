# Cyber Incident Desk

Cyber Incident Desk is a C++17 terminal project for tracking fictional cybersecurity incidents. It helps a responder see which active incidents need attention first, find a specific report by ID, and correct an accidental status change.

## CS 210 connection

- A custom linked list keeps active incidents in severity order and preserves reporting order within each severity.
- A custom hash table owns incident records and finds them by numeric ID, including after resolution. A chain holds records whose IDs map to the same bucket.
- A custom stack records successful status changes so the most recent change can be undone first.

## Completed checkpoint work

The C++17 prototype builds and runs. Its terminal menu can add an incident, list active incidents, look up any ID, change status or resolve an incident, undo the latest successful status change, and exit. IDs start at 1 and increase throughout each run. Active reports are sorted Critical, High, Medium, then Low, with earlier reports first within each severity.

Resolved reports leave the active list and stay searchable. Undo restores the prior status and any affected list position. Whole-number choices and nonblank text are validated. Invalid fields cancel the current operation and return to the menu. End-of-input exits cleanly, including during an operation. The checkpoint specification is in [docs/INTERMEDIATE.md](docs/INTERMEDIATE.md).

## Build and run

Run these commands from the project root in the VS Code terminal.

```sh
mkdir -p build
clang++ -std=c++17 -Wall -Wextra -Wpedantic src/main.cpp src/incident_desk.cpp -o build/cyber_incident_desk
./build/cyber_incident_desk
```

## Tests and demo

Run these from the project root after building the application. The terminal check uses Python 3. The C++ application and core tests use only the standard library.

```sh
clang++ -std=c++17 -Wall -Wextra -Wpedantic tests/core_tests.cpp src/incident_desk.cpp -o build/core_tests
./build/core_tests
python3 tests/terminal_flow.py ./build/cyber_incident_desk
./build/cyber_incident_desk < examples/checkpoint-input.txt
```

Apple clang 16.0.0 built the application and core tests without warnings. All five core test groups and the terminal demo, invalid-input, and end-of-input checks passed. See [examples/README.md](examples/README.md) for the demonstration and observed output.

## Known issues and limitations

- The prototype uses fictional records and in-memory storage. Exiting clears the session's incidents and undo history. After creation, reports support status changes and remain searchable until exit.
- The hash table has 17 fixed buckets. Chains grow as the number of records increases.
- UndefinedBehaviorSanitizer passed, and the core checks and demo also ran under Guard Malloc. The local AddressSanitizer runtime aborts during startup, including on an empty program, and the system leak checker could not inspect the process. See [HANDOFF.md](HANDOFF.md) for details.

## Remaining work

Both partners still need to review the implementation and reproduce the demo. Confirm the checkpoint submission details in Canvas and address findings from partner review. Possible later extensions include saving and loading, filters, and summary statistics. See the [milestone plan](docs/PLAN.md).

## Partner workflow

Agree together on how to divide work by milestone or component. Use feature branches, review changes together before merging into `main`, and follow the [manual Git workflow](AGENTS.md#manual-git-workflow). Both students should build and run the program and be able to explain how each of the three structures works, how the structures stay consistent, and what their operations cost.

## Authors and AI assistance

- James Clarke
- Tyler Rex

AI assisted with project setup, the checkpoint implementation, verification, and documentation. Both students still need to review the code and practice explaining its implementation and behavior.
