# Final project video script

Target length: 4 minutes 45 seconds (the limit is 5 minutes). T = Tyler, J = James. Lines in quotes are spoken. Lines in brackets are actions.

## Before recording

Run these in the project folder. They rebuild the five demo incidents, so the numbers in the video match the slides and report.

```sh
rm -f incidents.txt
make
cp examples/network.txt .
./build/cyber_incident_desk < examples/final-demo-input.txt > /dev/null
make clean
```

`make clean` removes only the built programs, so the live compile in the video starts from scratch. Open these before you start recording:

- `docs/Rex_Tyler_FinalPresentation.pdf` in full screen.
- A terminal in the project folder with a large font.
- A browser window. Leave it empty until the dashboard starts.

The dashboard saves after every click. After a practice run, repeat the commands above to reset the data.

## 0:00 to 0:30, slide 1: introduction and problem (T)

"Hi, I'm Tyler Rex, and this is James Clarke. Our CS 210 final project is Cyber Incident Desk, a C++17 tool for tracking security incidents. Reports come in out of order, the most urgent case has to be worked first, mistakes have to be reversible, and when one machine is hit, analysts need to know what else is exposed. All of our data is fictional."

## 0:30 to 1:00, slide 2: solution and architecture (J)

"The program has two front ends, a terminal menu and a browser dashboard, and they share one core. Only main.cpp and dashboard.cpp read input or print anything. The hash table owns every record. The linked list points to the active ones, and the stack and AVL tree store IDs. Saves go through a temporary file, so a failed save never damages the last good one. The dashboard only accepts requests from this computer."

## 1:00 to 1:50, slide 3: data structures and algorithms (T, then J)

T: "Every chapter has a job. Binary search maps a device name to a graph vertex, and merge sort orders our results because it is stable and O(n log n) in every case. The sorted linked list is the active queue: severity first, then oldest. The stack gives us undo, and the hash table finds any incident by ID in expected constant time."

J: "The AVL tree groups incidents by device. Device names often arrive in sorted order, which would turn a plain binary search tree into a list. The min-heap is the priority queue for both Dijkstra and Huffman. BFS gives the blast radius, and Dijkstra finds the cheapest path. For chapter 11, longest common subsequence warns about duplicate reports, and Huffman coding measures how small the case archive could be."

## 1:50 to 2:20, slide 4: complexity and testing (J)

"Lookup by ID is expected O(1) because we rehash before the load factor passes 0.75. The worst case is O(n) if every ID lands in one bucket. The device tree stays O(log d), BFS is O(V + E), and Dijkstra is O((V + E) log V). We have fifteen core test groups, nine terminal tests, and two dashboard tests. They also pass under the undefined behavior sanitizer."

## 2:20 to 4:10, live demo (T drives, J explains)

[Switch to the terminal.]

T: "Let's compile it from scratch."

```sh
make
```

J: "One Makefile builds the terminal program, the dashboard, and the tests, with no compiler warnings."

```sh
make test
```

T: "All three suites pass. Now the terminal program."

```sh
./build/cyber_incident_desk
```

[Type `2`.]

J: "This is the linked list. Report 3 is Critical, so it comes first. Reports 4 and 5 are both High, and 4 is older, so the tie keeps 4 ahead."

[Type `12`, then `ws-07`, then `dc-01`.]

J: "Breadth-first search counts links, but Dijkstra counts cost. The route with the fewest links costs 9. Dijkstra finds a three-link route through server-test that costs 6."

[Type `6` to exit. Then start the dashboard.]

```sh
./build/incident_dashboard
```

[The browser opens at 127.0.0.1:8080. If it doesn't, open that address.]

T: "The dashboard calls the same C++ code."

[Click incident #3 in Active queue. Under Blast radius, keep 2 hops and click Show blast radius.]

J: "From ws-07, BFS reaches nine devices within two links. Active incidents 5 and 4 are two links away. Report 2 is resolved, so it is not counted."

[Click #4. Click Resolved. It leaves the queue. Click Undo last change.]

T: "Resolving 4 takes it off the list, but the hash table keeps it. Undo pops the stack and puts it back in the same place, ahead of 5."

[In Archive compression, click Build Huffman code.]

J: "Huffman coding stores the case text in 57 percent of the fixed 8-bit size, and decoding gives back the exact text."

[In Add incident, enter title `Failed admin login attempts`, device `server-test`, severity High, Evidence note `Repeated failures in the fictional log`. Click Add.]

T: "This title is close to report 4. LCS scores it 83 percent similar, so the dashboard warns us before we file a duplicate."

[Switch back to the terminal and press Ctrl+C to stop the dashboard.]

## 4:10 to 4:45, slide 5: results and conclusions (T, then J)

T: "The results match what we designed for. The queue order is 3, 4, 5, 1, 2, and undo restores it. Dijkstra finds cost 6 instead of 9. Huffman shrinks the text to 57 percent. And after 31 sorted inserts, the AVL tree has height 5 instead of 31."

J: "Every CS 210 structure solved a real step in incident response. Next, we'd add full editing, file locking for several analysts, writing the compressed archive to disk, and editing the network map from the dashboard. Thanks for watching."

## If something goes wrong while recording

- `make` says "Nothing to be done": you skipped `make clean`. Say "it's already built" and continue.
- Port 8080 is busy: run `./build/incident_dashboard 8090` and open `http://127.0.0.1:8090`.
- The numbers differ from the slides: a practice run changed `incidents.txt`. Stop, rerun the "Before recording" commands, and record again.
