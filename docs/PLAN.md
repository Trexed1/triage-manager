# Project plan

Milestones 0 and 1 are complete locally. The verified prototype uses three custom data structures through the terminal menu. Partner review and Canvas submission are separate steps that remain open.

## Milestone 0 — Buildable setup

- Created the project instructions, README, handoff, milestone plan, checkpoint outline, and planned examples.
- Compiled and ran the initial C++17 starter inside `build/` and recorded the output during setup. The working checkpoint supersedes the starter.

## Milestone 1 — Small working build checkpoint

- Implemented the owning hash table, ordered linked list, undo stack, and `IncidentDesk` operations in `src/incident_desk.h` and `src/incident_desk.cpp`. Connected all six menu choices in `src/main.cpp`, with input validation and end-of-input handling.
- Added `tests/core_tests.cpp`, `tests/terminal_flow.py`, and `examples/checkpoint-input.txt`. `./build/core_tests` passed five test groups. `python3 tests/terminal_flow.py ./build/cyber_incident_desk` passed the demo, invalid-input, and end-of-input checks. The scripted demo ran to completion. Both test suites also passed with UndefinedBehaviorSanitizer. The core tests and demo ran under Guard Malloc. See [HANDOFF.md](../HANDOFF.md) for the commands and the AddressSanitizer and leak-check limitations.
- Updated `README.md` with verified build and test steps, `docs/INTERMEDIATE.md` with the checkpoint summary, and `examples/README.md` with the demo and observed output. Confirm Canvas submission steps and follow the manual Git workflow when publishing the checkpoint.

## Milestone 2 — Core functionality and robustness

- Review the checkpoint with both partners, address issues they find, and complete any remaining agreed core behavior. Start by running the provided demo and reviewing how `IncidentDesk` updates the three structures.
- Preserve the verified behavior for malformed IDs, unchanged status requests, and empty structures. Extend the checks where review identifies gaps.
- Review ownership, unique active-list membership, and consistency across repeated undo. Retry AddressSanitizer and leak detection on a toolchain where they can start and inspect the process.

## Milestone 3 — Verification and reproducible demonstration

- Reproduce the documented build, tests, and demo from a fresh checkout. The checkpoint checks already cover severity and reporting order, successful and unsuccessful ID searches, resolution, undo, and empty structures.
- Both partners reproduce the demonstration, review the core implementation, and practice explaining each structure, its invariants, and its operation costs.

## Milestone 4 — Final documentation and submission

- Finish the README and source documentation, and verify that the GitHub repository contains the source, examples, and build and run instructions.
- Prepare a five-slide presentation, a five-page PDF report using the project formatting rules, and a video lasting at most five minutes.
- Confirm Canvas requirements, exact deadlines and cutoff times, and the submission steps for each student. December 11 was reported in lecture as the final deadline and awaits Canvas confirmation.

## Implemented prototype design

Each incident has a unique numeric ID, a short title, an affected device or IP stored as text, a severity, a status, and a short description or evidence note. Severity is Critical, High, Medium, or Low. Status is Open, In Progress, or Resolved. A new incident starts Open. Use fictional records and assign IDs in increasing reporting order so the ID also gives a stable tie-breaker.

`IncidentTable` owns each record in a chain node. The 17-bucket array uses `id % 17` to select the chain and a full ID comparison to find the record. Entries stay alive for the session, including after resolution. `ActiveList` owns its list nodes, which hold read-only pointers to table records. `UndoStack` owns its own nodes with an ID and a previous status. `std::unique_ptr` owns the nodes and their next links. Each structure tears down its chain one node at a time. The desk destroys the stack and list before the table, keeping the records alive for as long as the list references them.

Order active incidents by severity from Critical through Low, then by ascending ID within each severity. Open and In Progress incidents each appear once in the list. Resolved incidents leave the list and remain searchable by ID. When a normal status change or an undo makes an incident active again, insert it using the same ordering rule. When a change makes it Resolved, remove it from the list. Moving between Open and In Progress leaves its position unchanged. Keep the data operations separate from the menu so the core behavior can be checked directly.

`IncidentDesk::changeStatus` validates a request before applying it and pushing an undo entry. Missing IDs, invalid status choices, and unchanged status leave the stack as it was. `IncidentDesk::undo` reads the top entry, restores the prior status and list membership, and then pops the entry. Successful changes undo in reverse order.

For `a` active incidents, ordered list insertion, removal by ID, and listing take O(a) time in the worst case. Listing returns a vector of pointers using O(a) temporary space. The hash table prepends new nodes in O(1) because the desk supplies unique IDs. With `n` records and `b` buckets, a lookup takes expected O(1 + n/b) with well-distributed IDs and worst-case O(n) if all records collide. Expected O(1) requires bounded load. The fixed bucket count here means average chains grow with the record count. Stack push, top, and pop take O(1). A status change or undo also needs a lookup and any applicable list update. An add also needs an ordered list insertion.

## Optional extensions

Saving and loading, filtering, summary statistics, and extra categories can be considered after the core work. Keep the prototype focused on an in-memory terminal workflow with fictional records.

## Recent work

- 2026-12-06 — Implemented the checkpoint, ran the core and terminal checks, and documented the demo and verification limits.
- 2026-12-05 — Completed the buildable starter and project planning documents.
