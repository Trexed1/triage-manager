# Project handoff

For a new chat, start with the [full LLM handoff](docs/LLM_HANDOFF.md). It includes the project structure, Tyler's rules, the current Assignment 13 submission package, and the next steps.

## Current status

**December 10, final project update.** Chapter 11 is now implemented: longest common subsequence gives a duplicate-report warning, and Huffman coding gives an archive compression report. Every CS 210 chapter from 1 through 11 now has a job in the program. A Makefile builds everything. The Final Project 2 package is drafted: the five-page report, five slides, the video script, and the Canvas post for tag `final-submission`. [Final project verification](#final-project-verification)

The Assignment 13 work (dashboard, post, one-page PDF, tag `assignment13`) was committed by Tyler as `72b5859`. On December 10 Tyler merged GitHub's `main` (PR #2's merge `1816b2d`), committed Chapter 11, the Makefile, and the final package on `main`, created tag `final-submission`, and pushed both. His output showed `1816b2d..c588b9e main -> main` and `[new tag] final-submission`. Tyler asked to drop the Claude `Co-Authored-By` line from that commit. The amend and force-push commands were given. The session's December 12 Git snapshot showed `main` at `fac06b8` ("Add Chapter 11 algorithms, Makefile, C++ tests, and final project package") with a clean tree, which matches the amend; Tyler has not pasted the push output. Do not add AI co-author lines to future commit messages.

**December 12.** Every submission document now carries the AI disclosure Tyler asked for: "We used AI (Claude) to help implement ideas, debug code, and create test cases." It is in the README, the report, slide 5, the Final Project 2 Canvas post, and a new Final Project 3 PDF. The README gained a table of the five required structures (list, stack and queue, hash table, tree, graph) with where and why. Final Project 3's Canvas upload takes one ZIP. Tyler believes the instructor wants the source as a PDF, so `build/Final_Submissions/4_Final_Project_3/Rex_Tyler_FinalProject3.zip` holds three PDFs: the three-page write-up, `Rex_Tyler_FinalProject3_SourceCode.pdf` (all 27 files, 4,979 lines, 119 pages, Times New Roman 12 pt; the first, middle, and last line of every file were found in its text), the slides, and Tyler's recorded video `CS210_Tyler_James_Video.mp4` (4:21, 1662×1080, 314 MB, copied unchanged from his Downloads; the zip is about 315 MB and passed `unzip -t`). These changes are not committed yet.

Still to do: Tyler commits the December 12 changes and moves tag `final-submission` to that commit, records the video (at most 5 minutes), posts Final Project 2 with the report, slides, and video link, writes two peer replies, and uploads the Final Project 3 files. The Final Project 2 brief gives Thursday, December 17, 2026, 11:59 p.m. Pacific as the due date.

## Final project verification

What changed: `src/text_algorithms.h` and `.cpp` add `longestCommonSubsequence`, `titleSimilarity` (`2 * LCS / (m + n)`, case-insensitive), `similarActiveIncidents` (threshold 0.75), `HuffmanCode` (built with the existing `MinHeap`), and `archiveReport`. Adding a report in either front end now warns about a possible duplicate. Menu option `13` and the dashboard's Archive compression panel show the Huffman report. The `Makefile` has `make`, `make test`, and `make clean`.

Commands run on December 10 from the project root.

```sh
make clean && make
make test
make clean && make CXXFLAGS="-std=c++17 -Wall -Wextra -Wpedantic -g -fsanitize=undefined -fno-sanitize-recover=undefined" test
make clean && make
```

All builds completed without warnings. Normal and UBSan runs reported `15 core test groups passed.`, `9 terminal test groups passed.`, and `2 dashboard test groups passed.` A clean build took about 7 seconds and `make test` under 1 second. New core groups check LCS values, similarity, duplicate matches, the textbook Huffman example (F=0, E=111, D=101, C=100, B=1101, A=1100, 224 bits, FACE = `01100100111`), one-symbol text, unknown symbols, and round-trip decoding. The new terminal group checks the 83% warning and the archive report.

The documented replay in `examples/README.md` matched every quoted line, including 339 characters, 2,712 to 1,543 bits (57%), and `'e' x36 -> 010`. No demo titles triggered a false duplicate: unrelated titles scored at most 59%, and "Failed admin login attempts" scored 83% against "Failed admin logins". A dashboard on a copy of the demo data returned the same compression numbers, nine blast-radius devices, the cost-6 path, and the 83% warning for that title. Headless Chrome screenshots were taken for the report and slides. AddressSanitizer was skipped because its runtime still aborts on this host.

Final package, all generated from the current files:

- `docs/Rex_Tyler_FinalReport.pdf`: five Letter pages, one per required section, only embedded Times New Roman 12 pt, inspected page by page with no clipping. It includes two dashboard screenshots, an architecture table (the diagram was removed on December 12 at Tyler's request), a chapter table, a complexity table, and the hash-table insert code. Source `make_report.py` was a session scratch file.
- `docs/Rex_Tyler_FinalPresentation.pdf`: five 16:9 slides, inspected as images. Slides use presentation styling rather than the Times 12 pt rule for documents.
- `docs/FINAL_VIDEO_SCRIPT.md`: a 4:45 script with speaker lines, reset commands, and live demo steps.
- `docs/Final_Canvas_Post.html`: since December 12, a short post with one code snippet; the complete source is the attached `Rex_Tyler_SourceCode.pdf`. The video link is the placeholder `VIDEO_LINK_HERE`.

The repository's local `incidents.txt` was deleted at Tyler's request and rebuilt from `examples/final-demo-input.txt`, so it holds the five demo incidents.

## Final files and design decisions

- `src/incident_desk.h` and `src/incident_desk.cpp` keep the original three custom structures and implement validated record import, filters, and counts. The December 9 extension adds table resizing and the AVL device index there, and the graph, queue, and heap in `src/network_map.*`. The table owns every record. The list owns its own nodes and points to table records. The stack owns its history entries. The list and stack are destroyed before the table.
- `src/incident_storage.h` and `src/incident_storage.cpp` implement versioned local storage. Load validates the whole dataset before opening the menu and reconstructs active membership from the loaded status. Save writes and closes a temporary file before the same-directory rename. `.gitignore` covers the working directory's `incidents.txt` and temporary saves.
- `src/main.cpp` connects filtering, summary, save, and the exit recovery choices to the terminal. The original choices `1` through `6` still run the checkpoint input. Successful edits mark the session dirty. Saves retain the current undo stack and loads start a fresh one.
- `tests/core_tests.cpp`, `tests/terminal_tests.cpp`, and `tests/dashboard_tests.cpp` cover checkpoint behavior and the new features. The terminal and dashboard suites give each test group its own temporary working directory. Until December 10 the terminal and dashboard suites were Python scripts (`terminal_flow.py`, `dashboard_flow.py`); the older verification logs below name them.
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

## Dashboard and submission verification

What changed on December 10: `src/dashboard.cpp` is a second front end that loads the same files and calls `IncidentDesk` and `NetworkMap`. `src/web_server.h` and `.cpp` provide a small single-threaded HTTP server bound to 127.0.0.1. It checks the Host header and requires an `X-Dashboard` header on POST requests. `dashboard/index.html` is the page. The dashboard saves after every successful change. `severityName` and `statusName` moved from `main.cpp` into the core so both front ends share them, and `NetworkMap::devices()` was added. `tests/dashboard_flow.py` starts the real dashboard on a free port in temporary folders.

```sh
clang++ -std=c++17 -Wall -Wextra -Wpedantic src/dashboard.cpp src/web_server.cpp src/incident_desk.cpp src/device_index.cpp src/network_map.cpp src/incident_storage.cpp -o build/incident_dashboard
python3 tests/dashboard_flow.py ./build/incident_dashboard
```

All three programs built without warnings. The suites reported `13 core test groups passed.`, `8 terminal test groups passed.`, and `2 dashboard test groups passed.` The same three suites passed with UndefinedBehaviorSanitizer builds of all three programs. The dashboard tests covered every route, the demo order, undo, filters, blast radius, the cost-6 path, invalid input, a refused POST without the header, a refused foreign Host, unknown paths and methods, special characters, saving and restart with empty undo, a missing network, and a rejected network file.

The page was also driven in headless Chrome through the DevTools protocol using a copy of the demo data. Opening `#3`, blast radius, resolve, undo, add, filter, cheapest path, and find-missing all showed the expected results, with no JavaScript errors. An added title containing `<b>` displayed as plain text. Screenshots were inspected for layout. The documented two-session replay still matched the guide.

The Canvas post `docs/Assignment13_Canvas_Post.html` was generated from the current files. It parsed as HTML, and all 21 embedded files matched the files on disk exactly. `docs/Rex_Tyler_Assignment13.pdf` was rendered with Chrome and checked: one Letter page, only embedded Times New Roman 12 pt, one-inch margins, black on white, no headers or footers, no clipping. Links go to the repository and `tree/assignment13`. Its code excerpt is `DeviceIndex::rotateRight`, copied exactly from the source.

## Chapter structures verification

What changed: `IncidentTable` now resizes into `2b + 1` buckets before its load factor would pass 0.75. Our own merge sort replaces both `std::sort` calls. `DeviceIndex` is an AVL tree of device names with incident IDs. `NetworkMap` is a weighted adjacency-list graph that uses binary search to turn device names into vertex numbers, `VertexQueue` for breadth-first search, and `MinHeap` for Dijkstra's algorithm. Menu options `10` through `12` use them. The save format is unchanged. `examples/network.txt` is the fictional sample map.

Commands run on December 9 from the project root, on arm64 macOS 27.2.1 with Apple clang 16.0.0 and Python 3.14.0.

```sh
mkdir -p build
clang++ -std=c++17 -Wall -Wextra -Wpedantic src/main.cpp src/incident_desk.cpp src/device_index.cpp src/network_map.cpp src/incident_storage.cpp -o build/cyber_incident_desk
clang++ -std=c++17 -Wall -Wextra -Wpedantic tests/core_tests.cpp src/incident_desk.cpp src/device_index.cpp src/network_map.cpp -o build/core_tests
./build/core_tests
python3 tests/terminal_flow.py ./build/cyber_incident_desk
```

Both builds completed without warnings. The runners reported `13 core test groups passed.` and `8 terminal test groups passed.` Before the tests were updated, the original seven core groups passed against the new code. The only terminal failure was the expected one: the invalid-input test used `10` as a bad menu choice, and that test now uses `13`.

New core groups cover: colliding IDs in one bucket, four resizes from 17 to 287 buckets for 200 records with the load factor never above 0.75, record addresses and active-list order surviving a resize, stable merge sort, binary search for present and missing values, AVL height 5 after 31 sorted or reversed inserts, the LR and RL cases, `valid()` after every insert, inorder order, the queue and heap, BFS hop order and limit, Dijkstra choosing the cost-6 path over the 2-link cost-9 path, unreachable and unknown devices, invalid links, and blast radius skipping Resolved cases. The new terminal group covers a missing network file, options `10` through `12` with their error messages, the device tree after restart, the summary's load factor, and five malformed network files that stop startup without being changed.

Both suites also passed with UndefinedBehaviorSanitizer, built with the same flags as the earlier runs and the two new source files. The documented replay in `examples/README.md` ran to completion. Every output line the guide quotes appeared in the transcript, including the cost-6 path, and the restart rebuilt the device tree with height 3. `examples/checkpoint-input.txt` still replayed in a fresh directory and exited 0. AddressSanitizer was not rerun because its runtime still fails on this host, as recorded earlier.

## Known limitations and next task

- The file assumes one editor at a time. For separate sessions on the same file, the last successful save wins. Reports support status editing. The hash table now resizes. Linked-list insertion is O(a), which suits this project size, with costs documented in the README.
- Tyler Rex and James Clarke should run the demo together and walk through how a record moves from add to lookup, resolution, undo, save, and restart. Both should be able to explain collision handling, list ordering, undo history, and record ownership.
- Record the video from `docs/FINAL_VIDEO_SCRIPT.md`, add its link to the Canvas post, and submit by December 17, 2026, 11:59 p.m. Pacific. Reset `incidents.txt` before recording, as the script describes.

## Intermediate checkpoint record

The intermediate proposal, original screenshot, and intermediate PDF remain historical artifacts. The checkpoint verification included the original five core test groups and scripted terminal checks. Its UndefinedBehaviorSanitizer runs passed. Guard Malloc also ran the core suite and demo. The AddressSanitizer and macOS leak-check limitations were recorded during the checkpoint. The one-page PDF was rendered and visually inspected with the menu and `Added incident #1.` confirmation visible.

## Assignment 13 Canvas draft

`docs/Assignment13_Canvas_Post.html` is the initial Canvas discussion draft. It links to the repository and published commit `8f76269195d5dff0002b88cb4d6336c611fdf946` and embeds all five application source files, both test files, and three sample input files. The embedded files were checked against the published source and validated by parsing the HTML. `docs/Rex_Tyler_Assignment13.pdf` is the single attachment, with the problem statement, an exact undo code excerpt, observed test results, and complexity analysis. The rendered PDF was checked for one Letter page, one-inch margins, 12-point embedded Times New Roman, and working link targets.

The final build and test commands above were rerun against the matching source. Both suites reported seven passing groups, and the two-session replay passed. The earlier build-checkpoint brief explicitly allowed any three course structures, and the final implementation brief specified our linked list, hash table, and stack. Assignment 13 says to use every structure taught. The syllabus or instructor's clarification is needed to resolve that discrepancy before changing the app or the pinned submission. The two peer replies need the classmates' actual posts. [Exact requirement comparison and next steps](docs/LLM_HANDOFF.md#resolve-the-structure-requirement-first)

## Recent work

- 2026-12-17 — Tyler pasted the "Final Project: FINAL SUBMISSION" brief (due December 17, 11:59 p.m. Pacific). It matches Final Project 2, and it requires the complete source pasted into the initial post. Added `docs/Final_Canvas_Post_with_full_source.html`: the short post plus all 25 files (src, dashboard page, Makefile, tests, fictional sample inputs). It no longer cites the source PDF. It parsed as well-formed HTML, and every embedded file matched the disk byte for byte after unescaping. It is copied to `build/Final_Submissions/3_Final_Project_2/` and `~/Downloads/CS210_Final_Submissions/3_Final_Project_2/`. `make clean && make && make test` built without warnings and passed 15/9/2. The video is 4:21 (261 s, 1080p). The report and slides still name tag `final-submission`. Open items: replace `VIDEO_LINK_HERE`, check where the tag points, and handle Tyler's request to remove Claude from GitHub's contributor list. That means removing the `Co-Authored-By` trailers by rewriting history, which needs a force push. Tyler runs every Git step himself. ASan skipped, same host failure as before. Not committed.
- 2026-12-12 — Built James Clarke's copies of all three submissions in `~/Downloads/For_James_Clarke/` (outside the repo, about 605 MB): Final Project 1 (`Clarke_James_Assignment13.pdf`, post), Final Project 2 (report, slides, source code PDF, video, post with the video set to "shown below"), Final Project 3 (`Clarke_James_FinalProject3.zip`), and a one-page `00_START_HERE_James.pdf`. Only file names, PDF titles, and file names quoted in the posts changed; slides were checked to match Tyler's (431 KB, screenshot intact) and the zip passed `unzip -t`. No repository files changed apart from this log.
- 2026-12-12 — At Tyler's request, replaced the Final Project 2 post's 25 embedded files with a short post (summary, the `IncidentDesk::undo` snippet checked against the source, results, AI disclosure) and an attached `Rex_Tyler_SourceCode.pdf` (all 27 files, 119 pages). The brief asks for complete embedded source; Tyler chose the short post knowing that. The full-source generator is kept as a scratch file. Not yet committed.
- 2026-12-12 — Prepared "Final Project 1: Proposal and Compiling Scaffold" (a Canvas discussion) in `build/Final_Submissions/5_Final_Project_1_Scaffold/` and the same folder in Downloads: a one-page `Rex_Tyler_Assignment13.pdf` (the filename the brief asks for) (Times New Roman only, inspected), a short post with the hash lookup snippet (checked against `src/incident_desk.cpp`), and a version of the post with the complete source, because the brief requires embedded complete source. Both point to tag `final-submission`. Final Project 3's zip also gained a 119-page source-code PDF and Tyler's video. Not yet committed.
- 2026-12-12 — At Tyler's request, replaced the architecture diagrams in the report (old Figure 2; the Huffman screenshot is now Figure 2) and on slide 2 with plain layer tables. Report still 5 pages, Times New Roman only; slide 2 and report page 2 inspected. Copies refreshed in `docs/`, `build/Final_Submissions/`, and `~/Downloads/CS210_Final_Submissions/`. Not yet committed.
