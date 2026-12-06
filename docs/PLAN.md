# Project plan

Milestone 0 is complete. Milestone 1, the working build checkpoint, is pending. The current source prints a startup message, and the prototype described here remains planned.

## Milestone 0 — Buildable setup

- Create the project instructions, README, handoff, milestone plan, checkpoint outline, and planned examples.
- Compile and run a minimal C++17 starter inside `build/` and record the command and output.
- Label the build checkpoint as pending while the prototype is still unimplemented.

## Milestone 1 — Small working build checkpoint

- Implement all three custom structures and use each in the same program flow. The linked list maintains the active ordering, the hash table finds records by ID, and the stack backs undo.
- Connect a terminal menu to add, list active, find by ID, change status or resolve, undo, and exit. Handle invalid menu input, missing IDs, and undo on an empty stack. Only successful changes to status create undo entries.
- Run meaningful checks or reproducible sample runs that show how the structures behave together. Record completed work, remaining work, and known issues in the README.
- Update the checkpoint outline and prepare a short submission summary that reflects the verified implementation. Have the students set up the GitHub repository through the manual workflow and confirm any Canvas submission steps.

## Milestone 2 — Core functionality and robustness

- Review the checkpoint with both partners, address issues found in checks or review, and complete any remaining agreed core behavior.
- Make input and edge-case handling consistent. Check malformed IDs, unchanged status requests, and operations on empty structures.
- Verify that every incident has one owner, the active list contains each active incident exactly once, and repeated undo keeps the record status and list membership consistent.

## Milestone 3 — Verification and reproducible demonstration

- Document the exact build and run commands. Verify severity ordering and reporting order within the same severity, successful and unsuccessful ID searches, resolution, undo, and empty structures.
- Record a short demonstration sequence both partners can reproduce. Both partners review the core implementation and practice explaining each structure, its invariants, and its operation costs.

## Milestone 4 — Final documentation and submission

- Finish the README and source documentation, and verify that the GitHub repository contains the source, examples, and build and run instructions.
- Prepare a five-slide presentation, a five-page PDF report using the project formatting rules, and a video lasting at most five minutes.
- Confirm Canvas requirements, exact deadlines and cutoff times, and the submission steps for each student. December 11 was reported in lecture as the final deadline and awaits Canvas confirmation.

## Required prototype design

Each incident has a unique numeric ID, a short title, an affected device or IP stored as text, a severity, a status, and a short description or evidence note. Severity is Critical, High, Medium, or Low. Status is Open, In Progress, or Resolved. A new incident starts Open. Use fictional records and assign IDs in increasing reporting order so the ID also gives a stable tie-breaker.

The hash table will be the sole owner of incident records. Use separate chaining with a bucket array and individually allocated entries. Keep entries alive for the session, including after resolution. The active singly linked list will hold read-only references to those records and own only its list nodes. Its references remain valid while the table entries are alive. Release the list before releasing the table. The stack will own its undo entries, each containing the incident ID and its previous status. This keeps status and other record fields in one place.

Order active incidents by severity from Critical through Low, then by ascending ID within each severity. Open and In Progress incidents each appear once in the list. Resolved incidents leave the list and remain searchable by ID. When a normal status change or an undo makes an incident active again, insert it using the same ordering rule. When a change makes it Resolved, remove it from the list. Moving between Open and In Progress leaves its position unchanged. Keep the data operations separate from the menu so the core behavior can be checked directly.

Add an undo entry after a successful status change. Treat missing IDs, invalid input, and unchanged status as unsuccessful. Undo restores the prior status and active-list membership without creating another undo entry. Multiple undos operate in reverse order of the successful changes.

For `a` active incidents, an ordered list insertion, removal by ID, or full listing takes O(a) time in the worst case. For `n` records and `b` buckets with well-distributed IDs, expected hash lookup time is O(1 + n/b), which is O(1) while the load stays bounded. A lookup can take O(n) if records collide into one bucket. A linked stack can push and pop in O(1). Undo also incurs the record lookup and any necessary list update.

## Optional extensions

Saving and loading, filtering, summary statistics, and extra categories can be considered after the core work. Keep the prototype focused on an in-memory terminal workflow with fictional records.
