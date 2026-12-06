# Project handoff

## Current status

**Milestone 0 setup is complete. Milestone 1 build checkpoint is implemented and verified locally.** The terminal application meets the supplied build, data-structure, core-flow, README, and testing criteria. Partner review and Canvas submission details remain open.

## Files changed

- `src/incident_desk.h` defines the incident fields, three custom structures, and public core operations. `src/incident_desk.cpp` implements them. `src/main.cpp` handles the menu, input validation, and display.
- `tests/core_tests.cpp` checks the core directly. `tests/terminal_flow.py` runs the compiled application against the demo, invalid input, and end-of-input. `examples/checkpoint-input.txt` supplies the fictional demo inputs and `examples/README.md` explains the run and shows observed results.
- `README.md` records the implementation, limitations, and verified instructions. `docs/INTERMEDIATE.md` describes the concept, specification, and checkpoint. `docs/PLAN.md` records completed and remaining milestones and the design invariants.
- `docs/INTERMEDIATE.md` is the editable draft for `docs/CS210_Intermediate_Proposal.pdf`. Both credit Tyler Rex and James Clarke and give the known repository URL. The README retains the build and demo instructions.

## Build and checks run

The following commands ran successfully from the project root with Apple clang 16.0.0 and Python 3.14.0. Both builds completed without compiler warnings or errors. The core runner printed `5 core test groups passed.` The terminal runner printed `Terminal demo, invalid input, and EOF checks passed.` The standalone demo printed the expected severity and tie order, showed the resolved record by ID, restored it to its original priority position with undo, and exited with status 0.

```sh
mkdir -p build
clang++ -std=c++17 -Wall -Wextra -Wpedantic src/main.cpp src/incident_desk.cpp -o build/cyber_incident_desk
clang++ -std=c++17 -Wall -Wextra -Wpedantic tests/core_tests.cpp src/incident_desk.cpp -o build/core_tests
./build/core_tests
python3 tests/terminal_flow.py ./build/cyber_incident_desk
./build/cyber_incident_desk < examples/checkpoint-input.txt > build/checkpoint-output.txt
```

A direct run of `./build/cyber_incident_desk` in a terminal also passed. It listed an empty desk, added and found a fictional High incident, moved it out of the active list on resolution, restored it to Open on undo, and exited with status 0. The final documentation review verified local links, the build instructions, and the observed excerpts against the captured demo output.

Both suites also passed with UndefinedBehaviorSanitizer and emitted no sanitizer diagnostics.

```sh
clang++ -std=c++17 -Wall -Wextra -Wpedantic -g -fsanitize=undefined -fno-sanitize-recover=undefined src/main.cpp src/incident_desk.cpp -o build/cyber_incident_desk_ubsan
clang++ -std=c++17 -Wall -Wextra -Wpedantic -g -fsanitize=undefined -fno-sanitize-recover=undefined tests/core_tests.cpp src/incident_desk.cpp -o build/core_tests_ubsan
./build/core_tests_ubsan
python3 tests/terminal_flow.py ./build/cyber_incident_desk_ubsan
```

The AddressSanitizer and UndefinedBehaviorSanitizer builds compiled. Both aborted in the AddressSanitizer runtime at startup with a check failure at `sanitizer_malloc_mac.inc:189`. A minimal `int main() {}` probe failed at the same point. These runs could not check the application's memory behavior.

```sh
clang++ -std=c++17 -Wall -Wextra -Wpedantic -g -fsanitize=address,undefined -fno-omit-frame-pointer src/main.cpp src/incident_desk.cpp -o build/cyber_incident_desk_sanitized
clang++ -std=c++17 -Wall -Wextra -Wpedantic -g -fsanitize=address,undefined -fno-omit-frame-pointer tests/core_tests.cpp src/incident_desk.cpp -o build/core_tests_sanitized
./build/core_tests_sanitized
python3 tests/terminal_flow.py ./build/cyber_incident_desk_sanitized
printf '%s\n' 'int main() {}' | clang++ -std=c++17 -fsanitize=address -x c++ - -o build/asan_probe
./build/asan_probe
```

Guard Malloc loaded for the core suite and demo. The suite passed, and `cmp` confirmed that the demo output matched the regular run byte for byte. The allocator reported that its address-reuse setting could not be changed and that its alignment can miss some overruns. The macOS `leaks` utility could not get the process task port and provided no leak result.

```sh
DYLD_INSERT_LIBRARIES=/usr/lib/libgmalloc.dylib ./build/core_tests
DYLD_INSERT_LIBRARIES=/usr/lib/libgmalloc.dylib ./build/cyber_incident_desk < examples/checkpoint-input.txt > build/checkpoint-guard-malloc.txt
cmp build/checkpoint-output.txt build/checkpoint-guard-malloc.txt
leaks --atExit -- ./build/core_tests
leaks --atExit -- ./build/cyber_incident_desk < examples/checkpoint-input.txt > build/checkpoint-leaks.txt
```

## Design and invariants

The table owns the sole record for each ID. Its bucket chains accept collisions and compare the complete ID on lookup. List nodes point to the table records and sort by severity then ascending ID. A status change removes or reinserts a list node only when crossing between active and Resolved. Newly needed nodes are allocated before the owning structures commit their changes. Undo uses the top entry's ID and former status, applies the same list update rules, and removes that entry after a successful restore. Each structure releases its own nodes, and the desk releases the active list before the records it references.

## Intermediate submission PDF

The documented application and core-test builds, `./build/core_tests`, `python3 tests/terminal_flow.py ./build/cyber_incident_desk`, and the redirected demo in the first command block were rerun for the PDF. Both builds and all checks passed. The demo again listed IDs `3, 4, 5, 1, 2`, found incident `4` after resolution, and restored it to In Progress ahead of `5` on undo.

The PDF was generated from the Markdown draft using the installed Times New Roman face at 12 points. `pdfinfo` confirmed one US Letter page and the correct clickable repository URL. `pdffonts` confirmed that the Times New Roman face is embedded. I rendered and inspected the page using `pdftoppm` and used `pdftotext -bbox-layout` to verify the complete text against the draft and check that it fits within the one-inch margins. The rendered page had legible left-aligned paragraphs and no clipping.

## Open items and next task

- James Clarke and Tyler Rex should run the demo and review ownership, insertion order, collision handling, and undo together. Confirm the exact Canvas deadline, cutoff, submission format, and per-student steps. The checkpoint was reported as due this weekend and the final as due December 11.
- The student's terminal output confirms that local `main` tracks `origin/main` and that the last push reported `Everything up-to-date`. The provided status showed the checkpoint changes were unstaged or untracked. The next Git step is to create a checkpoint feature branch based on `main` and prepare the checkpoint changes for review.
- The checkpoint stores records and history for the current process only. Follow the manual Git workflow to save the checkpoint, and retry AddressSanitizer and leak detection on a supported environment when available.

## Recent work

- 2026-12-06 — Rebuilt and tested the checkpoint, updated the editable proposal, and generated and verified the one-page intermediate PDF for Tyler Rex and James Clarke.
- 2026-12-06 — Credited James Clarke and Tyler Rex, added standalone build and demo instructions to the checkpoint write-up, and recorded the student's Git output.
- 2026-12-06 — Implemented the checkpoint menu and core, added tests and a scripted demo, verified behavior, and documented the toolchain limits.
- 2026-12-05 — Created the setup files in the workspace root, documented the initial design, and built and ran the starter.
