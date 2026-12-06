# Project handoff

## Current status

**Milestone 0 is complete. Final Project 2: Build Checkpoint remains pending.** The starter compiles, prints two lines, and exits. The custom data structures, terminal menu, incident operations, and behavior checks are still planned.

## What changed

- `AGENTS.md` records project instructions, the student-run Git workflow, and future PDF formatting requirements.
- `README.md` explains the project, current status, verified build steps, and partner workflow.
- `docs/PLAN.md` defines the milestones, record ownership, priority rules, and undo behavior.
- `docs/INTERMEDIATE.md` outlines the checkpoint and records what still needs confirmation.
- `examples/README.md` describes planned inputs and expected results.
- `src/main.cpp` prints the startup messages. `.gitignore` covers local build outputs, temporary files, compiler artifacts, and OS clutter.

## Checks run

- `rg --files --hidden -g '!.git' -g '!node_modules'` and `ls -la` showed an empty workspace before editing. The project and ancestor directories checked had no `AGENTS.md`.
- `command -v clang++` and `clang++ --version` confirmed Apple clang 16.0.0 was available.
- The following commands ran successfully. The compiler emitted no warnings or errors, and the starter exited with status 0.

```sh
mkdir -p build
clang++ -std=c++17 -Wall -Wextra src/main.cpp -o build/cyber_incident_desk
./build/cyber_incident_desk
```

```text
Cyber Incident Desk.
Setup complete; incident-triage prototype not implemented yet.
```

- A setup review confirmed all eight requested files, local Markdown links, and the documented build commands. A second run matched the expected startup output exactly. The file inventory passed after excluding the generated `build/` directory and OS clutter covered by `.gitignore`.
- Data-structure and core-flow checks are pending because those features are awaiting implementation.
- The initial inspection mistakenly invoked `git status` before the manual workflow was read. The command failed. Git state remains unverified pending student-provided output.

## Design decisions for the prototype

The chained hash table will own each record. The active linked list will reference those records and order them by severity and then by increasing ID, which represents reporting order. The undo stack will hold the ID and previous status for each successful change. Resolved incidents stay in the hash table. Undo restores the previous status and uses the regular insertion rule when returning an incident to the active list.

## Open items and next task

- Confirm the partner's name, repository state, and exact Canvas deadlines, cutoff times, and per-student submission steps. The checkpoint was reported by the student as due this weekend. The final deadline was reported in lecture as December 11.
- Obtain the student's `git status` output from the intended repository terminal before giving dependent Git guidance.
- At the start of Milestone 1, review the ownership design together. Define the incident record and implement the owning hash table, then connect the ordered list and undo stack to the core operations and terminal menu. Verify the combined flow before preparing the checkpoint submission.

## Recent work

- 2026-12-05 — Created the setup files in the workspace root, documented the prototype design, and built and ran the starter successfully.
