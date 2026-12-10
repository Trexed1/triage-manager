# Final demonstration

Build the program from the project root. Each replay creates a fresh working directory inside `build/` and copies the sample [network map](network.txt) into it, so both demo sessions use the same isolated `incidents.txt` and `network.txt`. The command prints the directory that holds the full transcripts and saved file. [Build instructions](../README.md#build-and-run)

```sh
(
  demo_root="$PWD"
  demo_dir=$(mktemp -d "$demo_root/build/final-demo.XXXXXX") || exit 1
  cd "$demo_dir" || exit 1
  cp "$demo_root/examples/network.txt" network.txt &&
  "$demo_root/build/cyber_incident_desk" < "$demo_root/examples/final-demo-input.txt" > first-run.txt &&
  "$demo_root/build/cyber_incident_desk" < "$demo_root/examples/final-restart-input.txt" > restart.txt &&
  printf '%s\n' "$demo_dir"
)
```

The [first input file](final-demo-input.txt) adds five fictional reports and shows the core operations and the network features. The [restart input file](final-restart-input.txt) runs the application again against the saved file.

## Walkthrough

1. Add Medium, Low, Critical, High, and High reports in that order. List the active cases with `2`. The linked list shows `3, 4, 5, 1, 2`, keeping the older High report ahead of the newer one.
2. Find `4` with `3`. Hash lookup shows its title, severity, affected device, status, and evidence note.
3. Use `4` to move report `4` to In Progress and then Resolved. It disappears from the active list and remains searchable. Choose `5` to undo the resolution. The stack restores In Progress and the list places `4` ahead of `5` again.
4. Resolve `2`. With `7`, try High with All statuses, All severities with Resolved, and then Low with Resolved. The table supplies all records, so the last two filters can each find `2`.
5. Choose `10` to list devices A–Z. The AVL tree holds five devices with height 3, and an inorder traversal produces the sorted list.
6. Choose `11` for the blast radius of report `3` (ransomware on `ws-07`) within 2 hops. Breadth-first search reaches `core-switch` at 1 hop and seven devices at 2 hops. The device tree shows that `ws-15` has active report `5` and `server-test` has active report `4`. Report `2` on `ws-22` is Resolved, so it does not appear.
7. Choose `12` for the cheapest path from `ws-07` to `dc-01`. The direct route through `core-switch` has the fewest links but costs 1 + 8 = 9. Dijkstra's algorithm finds a cheaper route through `server-test` that costs 6.
8. Choose `13` for the archive compression report. Huffman coding stores the 339 characters of incident text in 1,543 bits instead of 2,712, which is 57%. Decoding gives back the exact text.
9. Choose `8` to count all five reports. The summary shows three Open, one In Progress, one Resolved, and four Active, plus 5 records in 17 hash buckets. Choose `9` to save and `6` to exit.
10. Restart in the same directory. List the four active cases, then look up `2` and confirm it remains Resolved. The summary matches the previous run, undo reports an empty history, and option `10` shows that the device tree was rebuilt from the saved records.

For a short live demonstration, explain the tie in step 1, the list and stack interaction in step 3, the hop count compared with path cost in steps 6 and 7, and what survives restart in step 10. The replay handles all menu input, leaving time to explain the output.

## Observed output excerpts

The first active list showed these rows.

```text
#3 | Suspected ransomware | Critical | Open
#4 | Failed admin logins | High | Open
#5 | Unusual admin session | High | Open
#1 | Suspicious email | Medium | Open
#2 | Outdated software | Low | Open
```

After resolving `4`, lookup showed `Status: Resolved`. Undo printed `Restored incident #4 to In Progress.` The first session's High filter and combined Low/Resolved filter included these rows.

```text
#4 | Failed admin logins | High | In Progress
#5 | Unusual admin session | High | Open
#2 | Outdated software | Low | Resolved
```

The device list, blast radius, and cheapest path showed these rows.

```text
Incidents by device (A-Z)
mailbox-test | #1
server-test | #4
ws-07 | #3
ws-15 | #5
ws-22 | #2
Device tree: 5 devices, height 3

Blast radius from ws-07 (incident #3), up to 2 hops
0 hops: ws-07 | active #3
1 hop: core-switch | no active incidents
2 hops: ws-15 | active #5
2 hops: ws-22 | no active incidents
2 hops: mail-gw | no active incidents
2 hops: vpn-gw | no active incidents
2 hops: server-test | active #4
2 hops: file-srv | no active incidents
2 hops: dc-01 | no active incidents

Cheapest path (cost 6, 3 links): ws-07 -> core-switch -> server-test -> dc-01

Archive compression (Huffman coding)
Incident text: 339 characters, 37 distinct symbols
Fixed 8-bit size: 2712 bits
Huffman size: 1543 bits (57% of fixed size)
Decoded text matches original: yes
Most common symbols:
  'e' x36 -> 010
  space x31 -> 1111
  'i' x23 -> 1010
  's' x23 -> 1011
  'a' x21 -> 1000
```

The first session saved successfully. After restarting, the active list showed these rows and the summary showed the same counts as before exit.

```text
#3 | Suspected ransomware | Critical | Open
#4 | Failed admin logins | High | In Progress
#5 | Unusual admin session | High | Open
#1 | Suspicious email | Medium | Open
```

```text
Total incidents: 5
Open: 3
In Progress: 1
Resolved: 1
Active: 4
Critical: 1
High: 2
Medium: 1
Low: 1
Hash table: 5 records in 17 buckets (load factor 0.29)
```

The restarted lookup showed `Status: Resolved` for report `2`. The undo command printed `No status changes to undo.` Both sessions exited successfully.

## Intermediate checkpoint replay

The [historical input](checkpoint-input.txt) still runs in a fresh working directory. It verifies the original order `3, 4, 5, 1, 2`, removes `4` after resolution, finds it by ID, and restores it to its original position as In Progress on undo. The final application also saves those changes when that script exits. [Intermediate proposal](../docs/INTERMEDIATE.md)
