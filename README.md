# Cyber Incident Desk

Cyber Incident Desk is a C++17 terminal application for tracking fictional cybersecurity incidents. It helps a responder prioritize active reports, find cases by ID, correct status changes, keep a case list across sessions, group cases by affected device, and use a fictional network map to see which nearby devices an incident could reach.

**Authors** Tyler Rex and James Clarke. [Project repository](https://github.com/Trexed1/triage-manager)

## Implemented features

- Add fictional reports, find them by ID, and change their status between Open, In Progress, and Resolved. New reports start Open, and each new ID exceeds the highest existing ID.
- List active reports by severity from Critical to Low, then by reporting order. Resolved reports remain searchable. Undo restores both status and the active-list position when applicable.
- Filter all records by severity and status and view matching rows in ascending ID order. Use `0` for All in either filter. View total, active, status, and severity counts from the current records, plus the hash table's bucket count and load factor.
- Load at startup, save from the menu, and save unsaved changes on exit. Undo history belongs to the current session and survives saves during that session.
- List every device A–Z with the IDs of its incidents (option `10`).
- Show the blast radius of an incident (option `11`): every device within 1 to 5 network links of the incident's device, with the active incidents on each one.
- Find the cheapest path between two devices on the network map (option `12`), where each link has a fictional cost.
- Warn when a new report's title closely matches an active report, a likely duplicate.
- Show how much Huffman coding would shrink an archive of all incident text, and confirm that decoding restores it exactly (option `13`).
- Use the same features from a local browser dashboard instead of the terminal menu. [Dashboard](#dashboard)

The historical intermediate proposal describes the earlier in-memory version. [Intermediate checkpoint](docs/INTERMEDIATE.md)

## Build and run

Run these commands from the project root in the VS Code terminal. `make` builds the terminal app, the dashboard, and the core tests into `build/`. `make test` builds everything and runs all three test suites.

```sh
make
cp examples/network.txt .
./build/cyber_incident_desk
```

Without `make`, build the terminal app directly:

```sh
mkdir -p build
clang++ -std=c++17 -Wall -Wextra -Wpedantic src/main.cpp src/incident_desk.cpp src/device_index.cpp src/network_map.cpp src/text_algorithms.cpp src/incident_storage.cpp -o build/cyber_incident_desk
```

Verified on arm64 macOS 27.2.1 with Apple clang 16.0.0. The whole project, including the tests, is C++17; the only other language is the dashboard page's HTML and JavaScript, which the browser needs. The build uses C++17 and POSIX temporary-file and socket functions. Choices `6` through `13` are Exit, Filter, View Summary, Save, List incidents by device, Blast radius, Cheapest path, and Archive compression report. Options `11` and `12` need a `network.txt` in the working directory. Copy the sample with `cp examples/network.txt .` before starting the program.

## Dashboard

The dashboard is a second front end for the same C++ core. `build/incident_dashboard` loads `incidents.txt` and `network.txt` from the working directory, starts a small web server that only this computer can reach, and opens the page in your browser. No extra libraries are needed.

```sh
clang++ -std=c++17 -Wall -Wextra -Wpedantic src/dashboard.cpp src/web_server.cpp src/incident_desk.cpp src/device_index.cpp src/network_map.cpp src/text_algorithms.cpp src/incident_storage.cpp -o build/incident_dashboard
cp examples/network.txt .
./build/incident_dashboard
```

The page is at `http://127.0.0.1:8080/`. To use another port, run `./build/incident_dashboard 8081`. Adding `#3` to the address opens incident 3 directly. Press `Ctrl+C` in the terminal to stop the server.

| Panel | What it does | Structure behind it |
|---|---|---|
| Summary | Counts by status and severity, plus the load factor | Hash table scan |
| Active queue | Open and In Progress cases in priority order; Undo button | Linked list; stack |
| Incident details | Find by ID, change status, blast radius | Hash table; stack; graph BFS with the queue and binary search |
| Add incident | New report | Hash table, AVL tree, linked list |
| Filter all incidents | Any severity and status, including Resolved | Hash table scan and merge sort |
| Incidents by device | Devices A–Z with their incidents and the tree height | AVL inorder traversal |
| Cheapest path | Lowest-cost route between two devices | Graph, Dijkstra, min-heap |
| Archive compression | Huffman code for all incident text | Huffman tree built with the min-heap |

The dashboard saves `incidents.txt` after every successful change, so stopping it never loses records. Undo history lasts until the dashboard stops, as in the terminal app. Run only one program at a time against the same `incidents.txt`, or one program's save can overwrite the other's.

`src/web_server.cpp` handles one request at a time, which keeps the data free of threading problems. It accepts only connections from this computer, requests addressed to `127.0.0.1` or `localhost`, and changes sent with the page's `X-Dashboard` header. Other websites open in the browser cannot add that header, so they cannot change incidents.

## Project files

| File | Role |
|---|---|
| `src/incident_desk.h`, `.cpp` | Core: incident record, hash table, linked list, undo stack, and `IncidentDesk`, which keeps them consistent |
| `src/device_index.h`, `.cpp` | AVL tree of devices and their incident IDs |
| `src/network_map.h`, `.cpp` | Queue, min-heap, network graph with BFS and Dijkstra, and blast radius |
| `src/algorithms.h` | Merge sort and binary search |
| `src/text_algorithms.h`, `.cpp` | Longest common subsequence for duplicate warnings, and Huffman coding |
| `Makefile` | `make` builds everything; `make test` runs every test |
| `src/incident_storage.h`, `.cpp` | Loading and saving `incidents.txt`; loading `network.txt` |
| `src/main.cpp` | Terminal menu |
| `src/dashboard.cpp`, `src/web_server.h`, `.cpp`, `dashboard/index.html` | Browser dashboard: routes that call the core, the small HTTP server, and the page |
| `tests/` | C++ tests: `core_tests.cpp` calls the core directly; `terminal_tests.cpp` and `dashboard_tests.cpp` run the real programs in temporary folders (`test_support.h` holds their shared helpers) |
| `examples/` | Demo inputs, the sample network, and the demo guide |
| `docs/` | Final report, slides, video script, Canvas posts, and earlier course write-ups |

## Local session file

The application reads and writes `incidents.txt` in the working directory. A missing file starts an empty desk. Invalid data or an unreadable file stops startup with an error and leaves the file available for recovery. Save writes a uniquely named temporary file beside the destination, checks writing and closing, then replaces the destination with a rename. The previous save survives a failed write or replacement.

The first line is `CYBER_INCIDENT_DESK 1`. The second line is the decimal record count. Each following line stores one incident in this form.

```text
17 2 2 "Failed \"admin\" logins" "lab\\server" "Review ticket | 81"
```

The fields are ID, severity, status, title, device or IP, and evidence note. Severity numbers `1` through `4` mean Critical, High, Medium, and Low. Status numbers `1` through `3` mean Open, In Progress, and Resolved. The three text fields use `std::quoted`, with backslash escaping for quotes and backslashes. Spaces and separators such as `|` are preserved. Files written by the app use one record per line and ascending ID order.

If an exit save fails, the menu offers a retry, an exit without saving, or a return to the menu. If input ends with an unsuccessful save, the program reports the failure and exits with a nonzero status. Saving retains the current undo stack. Restarting restores the records and starts with an empty stack.

## Network map file

The application reads `network.txt` from the working directory at startup and never writes it. A missing file gives an empty map, and options `11` and `12` then explain that no map is loaded. A malformed file stops startup with an error that names `network.txt`. [Sample network](examples/network.txt)

```text
CYBER_NETWORK 1
"ws-07" "core-switch" 1
"core-switch" "server-test" 3
```

Each line after the header is one undirected link: two quoted device names and a whole-number cost from 1 to 1000. A device cannot link to itself. Device names must match the incidents' device text exactly, including case.

## Tests and demo

Run `make test` from the project root. It builds everything and runs all three C++ test programs. The terminal and dashboard tests start the real programs in isolated temporary folders, including a simulated write failure, so they never touch your own `incidents.txt`. For the two-run sample and observed output, follow the [demo instructions](examples/README.md).

```sh
make test
```

Without `make`, the same tests are:

```sh
clang++ -std=c++17 -Wall -Wextra -Wpedantic tests/core_tests.cpp src/incident_desk.cpp src/device_index.cpp src/network_map.cpp src/text_algorithms.cpp -o build/core_tests
clang++ -std=c++17 -Wall -Wextra -Wpedantic tests/terminal_tests.cpp -o build/terminal_tests
clang++ -std=c++17 -Wall -Wextra -Wpedantic tests/dashboard_tests.cpp -o build/dashboard_tests
./build/core_tests
./build/terminal_tests ./build/cyber_incident_desk
./build/dashboard_tests ./build/incident_dashboard
```

All 15 core test groups, 9 terminal test groups, and 2 dashboard test groups passed, including a restart, a save failure, the network options, and the dashboard's safety checks. The UndefinedBehaviorSanitizer builds passed the same checks. [Verification log](HANDOFF.md#chapter-structures-verification)

## Required data structures: where and why

| Required structure | Where it is used | Why we chose it |
|---|---|---|
| List | `ActiveList` in `src/incident_desk.h`, a sorted singly linked list of active incidents | Analysts work the most severe case first. Keeping the list sorted on insert means listing the queue never needs a sort, and resolving a case unlinks it from any position. |
| Stack and queue | `UndoStack` in `src/incident_desk.h`; `VertexQueue` in `src/network_map.h` | Undo must reverse the newest change first, which is last-in, first-out. Breadth-first search visits devices in order of distance, which needs first-in, first-out. |
| Hash table | `IncidentTable` in `src/incident_desk.h`, separate chaining keyed by incident ID | Find by ID is the most common lookup and must also reach resolved cases. Hashing gives expected O(1) lookup instead of scanning every record. |
| Tree | `DeviceIndex` in `src/device_index.h`, an AVL tree keyed by device name | It lists devices A–Z with an inorder traversal, and rebalancing keeps the height O(log d) even when names arrive in sorted order. |
| Graph | `NetworkMap` in `src/network_map.h`, a weighted adjacency list | A network is a graph of devices and links. BFS finds the blast radius of an incident, and Dijkstra finds the cheapest path to a server. |

## Data structures and operation costs

Let `n` be total incidents, `a` active incidents, `b` hash buckets, `d` distinct devices, `k` filter matches, `u` undo entries, `s` serialized bytes, and `V` and `E` the devices and links on the network map. The core structures below are our own implementations. `std::vector` and `std::array` hold supporting data.

| Course chapter | Structure or algorithm | Where it is used | File |
|---|---|---|---|
| 1 Introduction | Arrays, vectors, Big-O analysis | Severity counts, temporary result lists, this section | `src/incident_desk.h` |
| 2 Searching | Hash lookup; binary search | Find by ID; turning a device name into a graph vertex number | `src/algorithms.h`, `src/network_map.cpp` |
| 3 Sorting | Merge sort | Ordering loaded records, filter results, saves, and graph device names | `src/algorithms.h` |
| 4 Lists | Sorted singly linked list | Active incidents in priority order | `ActiveList` |
| 5 Stacks and queues | Linked stack; linked queue | Undo history; breadth-first search | `UndoStack`, `VertexQueue` |
| 6 Hash tables | Separate chaining with resizing | Owns every record, keyed by ID | `IncidentTable` |
| 7 Trees | Binary search tree, recursion, inorder traversal | Devices A–Z with their incident IDs | `DeviceIndex` |
| 8 Balanced trees | AVL rotations (LL, RR, LR, RL) | Keeps the device tree's height at O(log d) | `DeviceIndex` |
| 9 Heaps | Array-based binary min-heap | Priority queue inside Dijkstra's algorithm | `MinHeap` |
| 10 Graphs | Weighted adjacency list, BFS, Dijkstra | Blast radius and cheapest path | `NetworkMap` |
| 11 Algorithms | Longest common subsequence (dynamic programming); Huffman coding (greedy, with a Huffman tree) | Duplicate-report warning; archive compression report | `src/text_algorithms.cpp` |

**Hash table.** The table owns the incident records. An ID goes into bucket `id % b`, and the chain in that bucket is searched by full ID. It starts with 17 buckets. Before an insert would push the load factor (`n / b`) above 0.75, it rehashes into `2b + 1` buckets (17, 35, 71, 143, …). Rehashing relinks the existing nodes without moving them in memory, so the linked list's pointers to records stay valid. Rehashing costs O(n + b), but doubling makes insertion amortized O(1). Lookup is expected O(1) because chains average at most 0.75 records, assuming IDs spread evenly over the buckets. Sequential IDs do spread evenly under `%`. In the worst case, when every ID lands in one bucket, lookup takes O(n).

**Linked list and stack.** The singly linked list owns nodes that point to active records. Inserting in priority order and removing by ID take up to O(a) time. The stack stores each successful change's ID and previous status, with O(1) push, peek, and pop. A status change or undo also needs a hash lookup and up to O(a) time if it moves a record into or out of the list.

**Merge sort and binary search.** Merge sort takes O(m log m) time for m items in every case and O(m) extra space. It is stable, so items with equal keys keep their order. Binary search over the sorted device names takes O(log V).

**AVL device index.** Each tree node holds one device name and the IDs of its incidents. Insertion uses ordinary recursive BST insertion and then rebalances on the way back up, so every node's balance factor stays at −1, 0, or 1. Insert and find take O(log d). An ordinary BST would take O(d) for devices added in sorted order. Listing devices is an inorder traversal, which takes O(d + n). The tree stores IDs, not pointers, and the hash table turns each ID into its record. Incidents are never deleted, so the tree needs no removal operation.

**Queue, heap, and graph.** The network map sorts the device names once, and a device's position in that sorted vector is its vertex number. Each vertex has a list of `(neighbor, cost)` edges, which takes O(V + E) space. Blast radius is a breadth-first search using the linked queue, taking O(V + E), and then looks up each reached device in the AVL tree. Cheapest path is Dijkstra's algorithm using the min-heap, taking O((V + E) log V). The heap may hold old entries for a vertex. Those are skipped when popped, which is simpler than a decrease-key operation. Dijkstra needs costs that are not negative, which the 1–1000 range guarantees.

**Chapter 11 algorithms.** The duplicate check fills an (m + 1) × (n + 1) table where each cell is the longest common subsequence of two title prefixes. That takes O(m · n) time and space per comparison, or O(a · m · n) against `a` active titles. Titles are short, so this is fast. Similarity is `2 · LCS / (m + n)`, ignoring case, and a match needs at least 0.75. In testing, unrelated demo titles scored at most 0.59, and near-duplicates scored 0.79 or more. Huffman coding counts the `c` characters of incident text, puts one leaf per distinct symbol `k` in the min-heap, and repeatedly merges the two smallest subtrees. That greedy step is O(k log k). Reading the codes off the tree recursively is O(k · depth), and encoding is O(c + total bits). Decoding walks the tree once per bit. Prefix-free codes mean each leaf ends exactly one symbol. Bits are kept as `'0'` and `'1'` characters so they can be shown and tested, and the report counts them as real bits.

**Other operations.** Filtering scans the buckets and merge-sorts the `k` matches, taking O(b + n + k log k). Statistics scan the buckets in O(b + n). Saving takes O(b + n log n + s). Loading parses the file, sorts records by ID, rebuilds the device tree and the linked list, and can take O(s + n log n + a²) because of ordered list insertion. Loading the network takes O(E log E) to sort and deduplicate names plus O(E log V) for the binary searches. The main structures use O(b + n + a + u + d) space, and the network map uses O(V + E).

## Known issues and limitations

- The session file is designed for one editor at a time. If two program instances edit the same file, the last successful save wins.
- Status is the only editable field after creation. The project uses fictional data and is intended for a terminal demonstration.
- The network map is read-only inside the program. Edit `network.txt` and restart to change it. Device names match only when the text is identical.
- The local AddressSanitizer runtime aborts before an empty test program can start. [Verification log](HANDOFF.md#final-verification)

## Remaining work

The [report](docs/Rex_Tyler_FinalReport.pdf), [slides](docs/Rex_Tyler_FinalPresentation.pdf), and [video script](docs/FINAL_VIDEO_SCRIPT.md) are finished. Still to do: record the video (five minutes at most), post the Final Project 2 discussion with the video link, and submit Final Project 3. [Milestone plan](docs/PLAN.md)

## Partner workflow

Agree together on how to divide work by milestone or component. Use feature branches, review changes together before merging into `main`, and follow the [manual Git workflow](AGENTS.md#manual-git-workflow). Both students should build and run the program and be able to explain how each structure in the chapter table works, how the structures stay consistent, and what their operations cost.

## AI disclosure

We used AI (Claude) to help implement ideas, debug code, and create test cases.
