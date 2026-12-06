# Cyber Incident Desk

Cyber Incident Desk is a C++17 terminal project for tracking fictional cybersecurity incidents. It helps a responder see which active incidents need attention first, find a specific report by ID, and correct an accidental status change.

## CS 210 connection

- A custom linked list keeps active incidents in severity order and preserves reporting order within each severity.
- A custom hash table owns incident records and finds them by numeric ID, including after resolution.
- A custom stack records successful status changes so the most recent change can be undone first.

## Current status

**Setup complete. Build checkpoint pending.** The project documentation and a two-line startup program are in place. The starter compiled and ran with Apple clang 16.0.0. The starter alone is insufficient for Final Project 2: Build Checkpoint.

The next milestone adds an interactive terminal menu to create incidents, list active incidents in priority order, search by ID, change status or resolve an incident, undo the latest successful status change, and exit. The menu, all three data structures, and the planned behavior checks are pending implementation. The first prototype will keep records in memory for the current run. See the [milestone plan](docs/PLAN.md) and [planned verification examples](examples/README.md).

## Build and run

Run these commands from the project root in the VS Code terminal.

```sh
mkdir -p build
clang++ -std=c++17 -Wall -Wextra src/main.cpp -o build/cyber_incident_desk
./build/cyber_incident_desk
```

The current program prints the project name and the setup status, then exits.

## Partner workflow

Agree together on how to divide work by milestone or component. Use feature branches, review changes together before merging into `main`, and follow the [manual Git workflow](AGENTS.md#manual-git-workflow). Both students should build and run the program and be able to explain how each of the three structures works, how the structures stay consistent, and what their operations cost.

## Authors and AI assistance

- Tyler Rex
- Partner name TODO

AI assisted with the setup documentation, proposed design, and starter. Both students still need to review this work and explain the important implementation decisions as the prototype is developed.
