We are Tyler Rex and James Clarke, and our CS 210 project is Cyber Incident Desk. This is our intermediate proposal and progress summary for Final Project 2: Build Checkpoint.

Security incidents vary in urgency. An analyst may need to investigate a critical workstation report while keeping track of lower-priority cases. The analyst needs a clear way to see which cases are active, find the details for a particular case, and track progress from reporting to resolution.

We proposed a C++17 terminal application to organize fictional incidents. The working prototype lets users add incidents, view active cases by severity, search by ID, change a case's status, resolve it, and undo the latest successful status change. Each report has a unique ID, title, affected device or IP address, severity, status, and evidence note. New cases start Open. Records and undo history last for one program session.

The prototype uses three data structures from CS 210. A singly linked list keeps active cases in severity order and preserves reporting order within each severity. A hash table stores each report and looks it up by ID, including after resolution. It uses chains for IDs that map to the same bucket. A stack saves the ID and previous status for each successful change so the most recent change can be undone first.

The application compiled successfully. Five groups of automated core tests and the scripted terminal checks passed. The demo placed the Critical report first and kept the two High reports in reporting order. Looking up case 4 showed the expected details. Resolving it removed it from the active list while keeping it searchable. Undo restored case 4 to In Progress and returned it ahead of case 5. The invalid-input and end-of-input checks also passed.

The working prototype and tests are complete locally. We still need to publish the checkpoint and confirm the Canvas submission details. For the final project, we plan to review the code together, test more cases, and prepare the presentation, report, and demo video. Possible extensions include saving and loading cases, filtering, and summary statistics.

The project repository is https://github.com/Trexed1/triage-manager.
