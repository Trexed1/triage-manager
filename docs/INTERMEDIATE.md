# Final Project 2: Build Checkpoint outline

## Project idea and CS 210 connection

Cyber Incident Desk helps a responder prioritize fictional security incidents and correct accidental status changes. The project uses a custom linked list to order active incidents, a custom hash table to find records by ID, and a custom stack to undo successful status changes in reverse order.

## Prototype scope

An in-memory C++17 terminal menu will support adding an incident, listing active incidents by priority, looking up an ID, changing status or resolving an incident, undoing the latest successful status change, and exiting. Resolved records will remain searchable. Undoing a resolution will restore the previous status and the correct place in the active list.

## Current status and verification

**Setup complete. Build checkpoint pending.** The working prototype is pending implementation. The starter alone is insufficient for the checkpoint. Apple clang 16.0.0 compiled the starter as C++17 with `-Wall -Wextra`. The executable printed the two startup lines and exited with status 0. Data-structure and core-flow tests have yet to be implemented and run.

## Remaining work

- Implement the three structures and connect them to the core operations and menu.
- Run meaningful checks or record reproducible sample runs covering ordering, search, status changes, undo, and invalid inputs.
- Update the README with verified behavior, remaining work, and known issues. Prepare a short submission summary and verify the GitHub repository through the student-run workflow.

## Submission details to confirm

Confirm the exact checkpoint deadline and cutoff time in Canvas. The student reported that it is due this weekend. Check what to submit, the required format, whether Canvas requests a PDF, and what each partner must submit. The presentation, five-page report, and video are final project deliverables in the current plan. Verify Canvas instructions for the checkpoint and final separately.
