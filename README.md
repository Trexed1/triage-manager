# Cyber Incident Desk

Cyber Incident Desk is a C++17 terminal application for tracking fictional cybersecurity incidents. It helps a responder prioritize active reports, find cases by ID, correct status changes, and keep a case list across sessions.

**Authors** Tyler Rex and James Clarke. [Project repository](https://github.com/Trexed1/triage-manager)

## Implemented features

- Add fictional reports, find them by ID, and change their status between Open, In Progress, and Resolved. New reports start Open, and each new ID exceeds the highest existing ID.
- List active reports by severity from Critical to Low, then by reporting order. Resolved reports remain searchable. Undo restores both status and the active-list position when applicable.
- Filter all records by severity and status and view matching rows in ascending ID order. Use `0` for All in either filter. View total, active, status, and severity counts from the current records.
- Load at startup, save from the menu, and save unsaved changes on exit. Undo history belongs to the current session and survives saves during that session.

The historical intermediate proposal describes the earlier in-memory version. [Intermediate checkpoint](docs/INTERMEDIATE.md)

## Build and run

Run these commands from the project root in the VS Code terminal.

```sh
mkdir -p build
clang++ -std=c++17 -Wall -Wextra -Wpedantic src/main.cpp src/incident_desk.cpp src/incident_storage.cpp -o build/cyber_incident_desk
./build/cyber_incident_desk
```

Verified on arm64 macOS 27.2.1 with Apple clang 16.0.0 and Python 3.14.0. The build uses C++17 and POSIX temporary-file functions. Choices `6` through `9` are Exit, Filter, View Summary, and Save, respectively.

## Local session file

The application reads and writes `incidents.txt` in the working directory. A missing file starts an empty desk. Invalid data or an unreadable file stops startup with an error and leaves the file available for recovery. Save writes a uniquely named temporary file beside the destination, checks writing and closing, then replaces the destination with a rename. The previous save survives a failed write or replacement.

The first line is `CYBER_INCIDENT_DESK 1`. The second line is the decimal record count. Each following line stores one incident in this form.

```text
17 2 2 "Failed \"admin\" logins" "lab\\server" "Review ticket | 81"
```

The fields are ID, severity, status, title, device or IP, and evidence note. Severity numbers `1` through `4` mean Critical, High, Medium, and Low. Status numbers `1` through `3` mean Open, In Progress, and Resolved. The three text fields use `std::quoted`, with backslash escaping for quotes and backslashes. Spaces and separators such as `|` are preserved. Files written by the app use one record per line and ascending ID order.

If an exit save fails, the menu offers a retry, an exit without saving, or a return to the menu. If input ends with an unsuccessful save, the program reports the failure and exits with a nonzero status. Saving retains the current undo stack. Restarting restores the records and starts with an empty stack.

## Tests and demo

Run these from the project root after building the application. The terminal suite creates isolated temporary sessions, including a simulated write failure. For the two-run sample and observed output, follow the [demo instructions](examples/README.md).

```sh
clang++ -std=c++17 -Wall -Wextra -Wpedantic tests/core_tests.cpp src/incident_desk.cpp -o build/core_tests
./build/core_tests
python3 tests/terminal_flow.py ./build/cyber_incident_desk
```

All seven core test groups and seven terminal test groups passed, including a restart and save failure. The UndefinedBehaviorSanitizer builds passed the same checks. [Verification log](HANDOFF.md#final-verification)

## Data structures and operation costs

The custom hash table owns the incident records. An ID goes into one of 17 buckets using `id % 17`, and the chain in that bucket is searched by full ID. With `n` incidents and `b` buckets, lookup is expected to take O(1 + n/b) time for well-distributed IDs and can take O(n) if records collide. The fixed bucket count means chains can grow as the file grows. Inserting a known-new record at the front of a bucket takes O(1) after validating its fields.

The singly linked list owns nodes that point to active records. Inserting in priority order and removing by ID take up to O(a) time for `a` active records. The custom stack stores each successful change's ID and previous status, with O(1) push, peek, and pop. A status change or undo also needs a hash lookup and up to O(a) time if it moves a record into or out of the list.

Filtering scans the buckets and sorts `k` matches, taking O(b + n + k log k) time. Statistics scan the buckets in O(b + n) time. Both operations use a temporary vector of record pointers, with up to O(n) extra space. Saving orders all records by ID and writes their encoded fields, taking O(b + n log n + s) time for a file of `s` bytes. Loading parses the file, sorts records by ID, and rebuilds the linked list by insertion, taking O(s + n log n + a²) time in the worst case.

## Known issues and limitations

- The session file is designed for one editor at a time. If two program instances edit the same file, the last successful save wins.
- Status is the only editable field after creation. The project uses fictional data and is intended for a terminal demonstration.
- The local AddressSanitizer runtime aborts before an empty test program can start. [Verification log](HANDOFF.md#final-verification)

## Remaining work

Both authors still need to review the implementation and reproduce the demo. The final presentation, five-page report, and video are separate deliverables. Confirm the Canvas requirements and each author's submission steps. [Milestone plan](docs/PLAN.md)

## Partner workflow

Agree together on how to divide work by milestone or component. Use feature branches, review changes together before merging into `main`, and follow the [manual Git workflow](AGENTS.md#manual-git-workflow). Both students should build and run the program and be able to explain how each of the three structures works, how the structures stay consistent, and what their operations cost.

## AI assistance and review

AI assisted with implementation, testing, and documentation. Tyler Rex and James Clarke still need to review the finished code and practice explaining its behavior.
