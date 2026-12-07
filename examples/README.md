# Final demonstration

Build the program from the project root. Each replay creates a fresh working directory inside `build/`, so both demo sessions use the same isolated `incidents.txt`. The command prints the directory that holds the full transcripts and saved file. [Build instructions](../README.md#build-and-run)

```sh
(
  demo_root="$PWD"
  demo_dir=$(mktemp -d "$demo_root/build/final-demo.XXXXXX") || exit 1
  cd "$demo_dir" || exit 1
  "$demo_root/build/cyber_incident_desk" < "$demo_root/examples/final-demo-input.txt" > first-run.txt &&
  "$demo_root/build/cyber_incident_desk" < "$demo_root/examples/final-restart-input.txt" > restart.txt &&
  printf '%s\n' "$demo_dir"
)
```

The [first input file](final-demo-input.txt) adds five fictional reports and shows the core operations. The [restart input file](final-restart-input.txt) runs the application again against the saved file.

## Walkthrough

1. Add Medium, Low, Critical, High, and High reports in that order. List the active cases with `2`. The linked list shows `3, 4, 5, 1, 2`, keeping the older High report ahead of the newer one.
2. Find `4` with `3`. Hash lookup shows its title, severity, affected device, status, and evidence note.
3. Use `4` to move report `4` to In Progress and then Resolved. It disappears from the active list and remains searchable. Choose `5` to undo the resolution. The stack restores In Progress and the list places `4` ahead of `5` again.
4. Resolve `2`. With `7`, try High with All statuses, All severities with Resolved, and then Low with Resolved. The table supplies all records, so the last two filters can each find `2`.
5. Choose `8` to count all five reports. The summary shows three Open, one In Progress, one Resolved, and four Active. Choose `9` to save and `6` to exit.
6. Restart in the same directory. List the four active cases, then look up `2` and confirm it remains Resolved. The summary matches the previous run, and undo reports an empty history.

For a short live demonstration, explain the tie in step 1, the list and stack interaction in step 3, and what survives restart in step 6. The replay handles all menu input, leaving time to explain the output.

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
```

The restarted lookup showed `Status: Resolved` for report `2`. The undo command printed `No status changes to undo.` Both sessions exited successfully.

## Intermediate checkpoint replay

The [historical input](checkpoint-input.txt) still runs in a fresh working directory. It verifies the original order `3, 4, 5, 1, 2`, removes `4` after resolution, finds it by ID, and restores it to its original position as In Progress on undo. The final application also saves those changes when that script exits. [Intermediate proposal](../docs/INTERMEDIATE.md)
