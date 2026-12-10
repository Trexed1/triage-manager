# Project plan

The application covers every CS 210 chapter from 1 through 11 and is verified locally. The Final Project 2 report, slides, video script, and Canvas post are drafted (Milestone 7). The package is on GitHub under tag `final-submission`. Still to do: Tyler and James record the video, and Tyler posts to Canvas and writes two peer replies. Due December 17, 2026, 11:59 p.m. Pacific.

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
- The five-slide presentation, five-page report, and video script are drafted. See Milestone 7.

## Milestone 5 — Chapter coverage extension

- Assignment 13 says the final project should use every data structure taught in CS 210. Tyler supplied the chapter list on December 9 and chose to cover Chapters 1 through 10 now and leave Chapter 11 (Huffman coding, greedy algorithms, dynamic programming) for later.
- Added load-factor tracking and rehashing to `IncidentTable` (Chapter 6), our own merge sort and binary search in `src/algorithms.h` (Chapters 2 and 3), an AVL device index in `src/device_index.*` (Chapters 7 and 8), and a weighted network graph with a linked queue, a min-heap, breadth-first search, and Dijkstra's algorithm in `src/network_map.*` (Chapters 5, 9, and 10).
- Menu options `10` through `12` list incidents by device, show the blast radius of an incident, and find the cheapest path between devices. Options `1` through `9` and the save format are unchanged. The read-only network map comes from `network.txt`, with a sample in `examples/network.txt`.
- Verified with 13 core test groups, 8 terminal test groups, both UndefinedBehaviorSanitizer builds, the documented two-session demo, and the checkpoint replay. [Verification log](../HANDOFF.md#chapter-structures-verification)
- Remaining: Tyler runs Git to put the work on a feature branch, reviews it, and publishes it. The Assignment 13 Canvas draft and PDF still describe published commit `8f76269` and need updating if the post should show this version. Both partners need to learn and rehearse the new structures.

## Milestone 6 — Dashboard and Assignment 13 package

- Added a local browser dashboard (`src/dashboard.cpp`, `src/web_server.*`, `dashboard/index.html`) that uses the same core as the terminal menu, with `tests/dashboard_flow.py`.
- Regenerated the Assignment 13 Canvas post with all current source and the one-page PDF. Both name tag `assignment13` as the submitted version.
- Remaining: Tyler commits on `main`, creates and pushes tag `assignment13`, checks the tag link, posts to Canvas with the PDF, and writes two peer replies. Then the final presentation, report, and video.

## Milestone 7 — Chapter 11 and final project package

- Added `src/text_algorithms.*`: LCS dynamic programming for a duplicate-report warning (75% title similarity) and greedy Huffman coding, built with the existing min-heap, for the archive compression report (menu option `13` and a dashboard panel). Added a Makefile.
- Verified with 15 core, 9 terminal, and 2 dashboard test groups, UndefinedBehaviorSanitizer, and the documented replay. [Verification log](../HANDOFF.md#final-project-verification)
- Prepared `docs/Rex_Tyler_FinalReport.pdf` (five pages), `docs/Rex_Tyler_FinalPresentation.pdf` (five slides), `docs/FINAL_VIDEO_SCRIPT.md`, and `docs/Final_Canvas_Post.html` (tag `final-submission`, video link placeholder).
- Committed and pushed on `main` with tag `final-submission` on December 10. Remaining: record the video and add its link, post to Canvas with the report and slides, and write two peer replies.

## Implemented design

Each incident has a unique numeric ID, a short title, an affected device or IP stored as text, a severity, a status, and a short description or evidence note. Severity is Critical, High, Medium, or Low. Status is Open, In Progress, or Resolved. A new incident starts Open. Use fictional records and assign IDs in increasing reporting order so the ID also gives a stable tie-breaker.

`IncidentTable` owns each record in a chain node. The 17-bucket array uses `id % 17` to select the chain and a full ID comparison to find the record. Entries stay alive for the session, including after resolution. `ActiveList` owns its list nodes, which hold read-only pointers to table records. `UndoStack` owns its own nodes with an ID and a previous status. `std::unique_ptr` owns the nodes and their next links. Each structure tears down its chain one node at a time. The desk destroys the stack and list before the table, keeping the records alive for as long as the list references them.

Order active incidents by severity from Critical through Low, then by ascending ID within each severity. Open and In Progress incidents each appear once in the list. Resolved incidents leave the list and remain searchable by ID. When a normal status change or an undo makes an incident active again, insert it using the same ordering rule. When a change makes it Resolved, remove it from the list. Moving between Open and In Progress leaves its position unchanged. Keep the data operations separate from the menu so the core behavior can be checked directly.

`IncidentDesk::changeStatus` validates a request before applying it and pushing an undo entry. Missing IDs, invalid status choices, and unchanged status leave the stack as it was. `IncidentDesk::undo` reads the top entry, restores the prior status and list membership, and then pops the entry. Successful changes undo in reverse order.

`loadIncidents` parses a versioned record file and constructs a desk from the validated dataset. The constructor imports records by ascending ID, rebuilds the active list, and leaves the undo stack empty. `saveIncidents` serializes current records to a temporary file beside the destination and replaces the previous save after writing and closing succeed.

`filterRecords` returns matching records in ID order, including resolved records when selected. `summary` counts current statuses and severities from the hash table. Both are read-only operations. [Operation costs](../README.md#data-structures-and-operation-costs)

## Recent work

- 2026-12-10 — Added Chapter 11 and the Makefile, and drafted the final report, slides, video script, and Canvas post.
- 2026-12-10 — Added the local dashboard and regenerated the Assignment 13 post and PDF.
- 2026-12-09 — Added the chapter-coverage extension (rehashing, merge sort, binary search, AVL device index, queue, heap, and network graph) and verified it locally.
- 2026-12-06 — Finished persistence, filters, and summary counts, and verified the final two-session demo.
- 2026-12-06 — Implemented the checkpoint, ran the core and terminal checks, and documented the demo and verification limits.
