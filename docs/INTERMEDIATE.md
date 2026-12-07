We are Tyler Rex and James Clarke, and our CS 210 project is Cyber Incident Desk. This is our intermediate proposal and progress summary for Final Project 2: Build Checkpoint.

Security incidents vary in urgency. An analyst may need to investigate a critical workstation report while keeping track of lower-priority cases. The analyst needs a clear way to see which cases are active, find the details for a particular case, and track progress from reporting to resolution.

We proposed a C++17 terminal application to organize fictional incidents. The working prototype lets users add incidents, view active cases by severity, search by ID, change a case's status, resolve it, and undo the latest successful status change. Each report has a unique ID, title, affected device or IP address, severity, status, and evidence note. New cases start Open. Records and undo history last for one program session.

The prototype uses three data structures from CS 210. A singly linked list keeps active cases in severity order and preserves reporting order within each severity. A hash table stores each report and looks it up by ID, including after resolution. It uses chains for IDs that map to the same bucket. A stack saves the ID and previous status for each successful change so the most recent change can be undone first.

The application compiled successfully as C++17. All five core test groups and the scripted terminal checks passed, including invalid input and end-of-input. In a sample run, examples/checkpoint-input.txt added five fictional reports. The active list showed IDs 3, 4, 5, 1, and 2 in priority order. Resolving case 4 left IDs 3, 5, 1, and 2 on the active list. Looking up case 4 printed "Status: Resolved". Undo printed "Restored incident #4 to In Progress." and returned case 4 ahead of case 5. The replay command and observed output are in examples/README.md.

The working prototype and tests are complete locally. The README lists completed work, remaining work, and known issues, along with build and test instructions. For the final project, we plan to review the code together, test more cases, and prepare the presentation, report, and demo video. Possible extensions include saving and loading cases, filtering, and summary statistics.

The project repository is https://github.com/Trexed1/triage-manager.

Terminal screenshot showing the menu and the confirmation after adding incident #1.

![Cyber Incident Desk terminal menu and Added incident #1 confirmation](<User attachment.png>)
