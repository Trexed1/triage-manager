# Project plan

The final application, tests, and reproducible demonstration are complete locally. Tyler Rex and James Clarke still need to review the finished code, rehearse the demo, and prepare the final submission materials.

## Milestone 0 — Buildable setup

- Created the project instructions, README, handoff, milestone plan, checkpoint outline, and planned examples.
- Compiled and ran the initial C++17 starter inside `build/` and recorded the output during setup. The working checkpoint supersedes the starter.

## Milestone 1 — Small working build checkpoint

- Implemented the owning hash table, ordered linked list, undo stack, and `IncidentDesk` operations in `src/incident_desk.h` and `src/incident_desk.cpp`. Connected all six menu choices in `src/main.cpp`, with input validation and end-of-input handling.
- Added `tests/core_tests.cpp`, `tests/terminal_flow.py`, and `examples/checkpoint-input.txt`. `./build/core_tests` passed five test groups. `python3 tests/terminal_flow.py ./build/cyber_incident_desk` passed the demo, invalid-input, and end-of-input checks. The scripted demo ran to completion. Both test suites also passed with UndefinedBehaviorSanitizer. The core tests and demo ran under Guard Malloc. See [HANDOFF.md](../HANDOFF.md) for the commands and the AddressSanitizer and leak-check limitations.
- Updated `README.md` with verified build and test steps, `docs/INTERMEDIATE.md` with the checkpoint summary, and `examples/README.md` with the demo and observed output. Confirm Canvas submission steps and follow the manual Git workflow when publishing the checkpoint.

## Milestone 2 — Final application and robustness

- Preserved the owning hash table, active linked list, and undo stack from the checkpoint. Added versioned save and load, two-criterion filtering, and summary counts.
- Verified that saves preserve session undo, that loads rebuild the active list, and that failed saves preserve the previous file. Startup rejects invalid data before opening the terminal menu.
- Checked EOF, invalid input, empty datasets, and malformed files. Both final suites passed with UndefinedBehaviorSanitizer. The local AddressSanitizer runtime failed to start even a minimal program. [Verification log](../HANDOFF.md#final-verification)

## Milestone 3 — Verification and reproducible demonstration

- Verified the documented build, test commands, and two-session demo locally. The replay starts with a fresh working directory and demonstrates ordering, lookup, resolution, undo, filtering, counts, saving, and restart. [Demo walkthrough](../examples/README.md)
- Both partners still need to reproduce the demo and review the implementation, including ownership, list membership, and operation costs.

## Milestone 4 — Final documentation and submission

- Review the completed README and later verify the published repository contains the final source, examples, and build and run instructions.
- Prepare a five-slide presentation, a five-page PDF report using the project formatting rules, and a video lasting at most five minutes.
- Confirm Canvas requirements, exact deadlines and cutoff times, and the submission steps for each student. December 11 was reported in lecture as the final deadline and awaits Canvas confirmation.

## Implemented design

Each incident has a unique numeric ID, a short title, an affected device or IP stored as text, a severity, a status, and a short description or evidence note. Severity is Critical, High, Medium, or Low. Status is Open, In Progress, or Resolved. A new incident starts Open. Use fictional records and assign IDs in increasing reporting order so the ID also gives a stable tie-breaker.

`IncidentTable` owns each record in a chain node. The 17-bucket array uses `id % 17` to select the chain and a full ID comparison to find the record. Entries stay alive for the session, including after resolution. `ActiveList` owns its list nodes, which hold read-only pointers to table records. `UndoStack` owns its own nodes with an ID and a previous status. `std::unique_ptr` owns the nodes and their next links. Each structure tears down its chain one node at a time. The desk destroys the stack and list before the table, keeping the records alive for as long as the list references them.

Order active incidents by severity from Critical through Low, then by ascending ID within each severity. Open and In Progress incidents each appear once in the list. Resolved incidents leave the list and remain searchable by ID. When a normal status change or an undo makes an incident active again, insert it using the same ordering rule. When a change makes it Resolved, remove it from the list. Moving between Open and In Progress leaves its position unchanged. Keep the data operations separate from the menu so the core behavior can be checked directly.

`IncidentDesk::changeStatus` validates a request before applying it and pushing an undo entry. Missing IDs, invalid status choices, and unchanged status leave the stack as it was. `IncidentDesk::undo` reads the top entry, restores the prior status and list membership, and then pops the entry. Successful changes undo in reverse order.

`loadIncidents` parses a versioned record file and constructs a desk from the validated dataset. The constructor imports records by ascending ID, rebuilds the active list, and leaves the undo stack empty. `saveIncidents` serializes current records to a temporary file beside the destination and replaces the previous save after writing and closing succeed.

`filterRecords` returns matching records in ID order, including resolved records when selected. `summary` counts current statuses and severities from the hash table. Both are read-only operations. [Operation costs](../README.md#data-structures-and-operation-costs)

## Recent work

- 2026-12-06 — Finished persistence, filters, and summary counts, and verified the final two-session demo.
- 2026-12-06 — Implemented the checkpoint, ran the core and terminal checks, and documented the demo and verification limits.
- 2026-12-05 — Completed the buildable starter and project planning documents.
