# Project handoff

## Current status

The final Cyber Incident Desk application, tests, and replay are complete and verified locally. The application preserves the checkpoint behavior and adds persistence, filtering, and summary statistics. Tyler Rex and James Clarke still need to review the implementation, rehearse the demo, and prepare the final presentation, five-page report, video, and submission. The current task was local implementation and verification.

## Final files and design decisions

- `src/incident_desk.h` and `src/incident_desk.cpp` keep the three custom structures and implement validated record import, filters, and counts. The table owns every record. The list owns its own nodes and points to table records. The stack owns its history entries. The list and stack are destroyed before the table.
- `src/incident_storage.h` and `src/incident_storage.cpp` implement versioned local storage. Load validates the whole dataset before opening the menu and reconstructs active membership from the loaded status. Save writes and closes a temporary file before the same-directory rename. `.gitignore` covers the working directory's `incidents.txt` and temporary saves.
- `src/main.cpp` connects filtering, summary, save, and the exit recovery choices to the terminal. The original choices `1` through `6` still run the checkpoint input. Successful edits mark the session dirty. Saves retain the current undo stack and loads start a fresh one.
- `tests/core_tests.cpp` and `tests/terminal_flow.py` cover checkpoint behavior and the new features. The terminal suite gives each test group its own temporary working directory.
- `examples/final-demo-input.txt` and `examples/final-restart-input.txt` replay the first session and restart. `examples/README.md` documents both runs and observed output. `README.md`, `docs/PLAN.md`, and `AGENTS.md` describe the final state and workflow.

## Final verification

Baseline before the final edits, run with Apple clang 16.0.0 on arm64 macOS 27.2.1 and Python 3.14.0.

```sh
mkdir -p build
clang++ -std=c++17 -Wall -Wextra -Wpedantic src/main.cpp src/incident_desk.cpp -o build/checkpoint_baseline
clang++ -std=c++17 -Wall -Wextra -Wpedantic tests/core_tests.cpp src/incident_desk.cpp -o build/checkpoint_core_baseline
./build/checkpoint_core_baseline
```

The baseline core test reported five passing groups. The original `tests/terminal_flow.py` passed against `build/checkpoint_baseline` in an isolated directory. A replay of `examples/checkpoint-input.txt` showed order `3, 4, 5, 1, 2`, resolution, lookup, and undo, and exited successfully.

Final builds and tests from the project root.

```sh
mkdir -p build
clang++ -std=c++17 -Wall -Wextra -Wpedantic src/main.cpp src/incident_desk.cpp src/incident_storage.cpp -o build/cyber_incident_desk
clang++ -std=c++17 -Wall -Wextra -Wpedantic tests/core_tests.cpp src/incident_desk.cpp -o build/core_tests
./build/core_tests
python3 tests/terminal_flow.py ./build/cyber_incident_desk
```

Both builds completed without warnings. The runners reported `7 core test groups passed.` and `7 terminal test groups passed.` The tests exercised preservation of fields with spaces, quotes, pipes, and backslashes, reconstruction of same-severity ties, new IDs, resolved lookup after restart, empty undo after restart, and undo after a save. The suite rejected invalid files without replacing them. A child process with a small file-size limit forced a temporary-file write or close failure. The previous save stayed byte-for-byte intact, retry remained available, and a separate EOF failure exited with status 1.

The documented replay in `examples/README.md` ran to completion in `build/final-demo.l1ty01`. It wrote `first-run.txt`, `restart.txt`, and `incidents.txt`. The first run showed all three filter combinations, saved five records, and restored case 4 on undo. The restarted active IDs were `3, 4, 5, 1`, case 2 was still Resolved, and undo was empty. Both runs showed total 5, Open 3, In Progress 1, Resolved 1, Active 4, with severity counts 1 Critical, 2 High, 1 Medium, and 1 Low.

Both test suites also passed with UndefinedBehaviorSanitizer.

```sh
clang++ -std=c++17 -Wall -Wextra -Wpedantic -g -fsanitize=undefined -fno-sanitize-recover=undefined src/main.cpp src/incident_desk.cpp src/incident_storage.cpp -o build/cyber_incident_desk_ubsan
clang++ -std=c++17 -Wall -Wextra -Wpedantic -g -fsanitize=undefined -fno-sanitize-recover=undefined tests/core_tests.cpp src/incident_desk.cpp -o build/core_tests_ubsan
./build/core_tests_ubsan
python3 tests/terminal_flow.py ./build/cyber_incident_desk_ubsan
```

```sh
printf '%s\n' 'int main() {}' | clang++ -std=c++17 -fsanitize=address -x c++ - -o build/final_asan_probe
./build/final_asan_probe
```

The probe compiled but aborted at runtime in `sanitizer_malloc_mac.inc:189` with exit status 134. AddressSanitizer testing of the application could not proceed on this host. Final verification used the local macOS build.

## Known limitations and next task

- The file assumes one editor at a time. For separate sessions on the same file, the last successful save wins. Reports support status editing. The fixed bucket count and linked-list insertion are suitable for this project size, with costs documented in the README.
- Tyler Rex and James Clarke should run the demo together and walk through how a record moves from add to lookup, resolution, undo, save, and restart. Both should be able to explain collision handling, list ordering, undo history, and record ownership.
- Prepare the final slides, report, and video from the reviewed implementation. Confirm the current Canvas requirements, cutoff, and individual submission steps. December 11 was reported in lecture as the final deadline and awaits Canvas confirmation.

## Intermediate checkpoint record

The intermediate proposal, original screenshot, and intermediate PDF remain historical artifacts. The checkpoint verification included the original five core test groups and scripted terminal checks. Its UndefinedBehaviorSanitizer runs passed. Guard Malloc also ran the core suite and demo. The AddressSanitizer and macOS leak-check limitations were recorded during the checkpoint. The one-page PDF was rendered and visually inspected with the menu and `Added incident #1.` confirmation visible.

## Recent work

- 2026-12-06 — Completed final persistence, filtering, summary counts, tests, and a two-session demo.
- 2026-12-06 — Added the student-supplied terminal screenshot to the intermediate PDF and verified the rendered layout.
- 2026-12-06 — Updated the intermediate PDF and draft with observed sample results.
- 2026-12-06 — Implemented the checkpoint menu and three structures and verified the first demo.
- 2026-12-05 — Completed the buildable starter and project plan.
