# Checkpoint demonstration

Build the application using the [README instructions](../README.md), then run this from the project root.

```sh
./build/cyber_incident_desk < examples/checkpoint-input.txt
```

The [input file](checkpoint-input.txt) supplies the same choices and text you would type in the terminal. The five reports are fictional.

## Expected behavior

1. Add Medium, Low, Critical, High, and High reports in that order. Listing active reports should show IDs `3, 4, 5, 1, 2`, with the earlier High report before the later one.
2. Find report `4`. The report should show its title, device, severity, status, and evidence note.
3. Change report `4` to In Progress and then Resolved. The next active list should show `3, 5, 1, 2`, and searching for report `4` should show Resolved.
4. Undo the resolution. Report `4` should return as In Progress and appear before report `5`. Exit.

## Observed results

The first listing in the verified run contained these rows.

```text
#3 | Suspected ransomware | Critical | Open
#4 | Failed admin logins | High | Open
#5 | Unusual admin session | High | Open
#1 | Suspicious email | Medium | Open
#2 | Outdated software | Low | Open
```

After resolution, the second listing showed IDs `3, 5, 1, 2`, and finding report `4` printed `Status: Resolved`. Undo printed `Restored incident #4 to In Progress.` The final listing contained these rows before the program exited with status 0.

```text
#3 | Suspected ransomware | Critical | Open
#4 | Failed admin logins | High | In Progress
#5 | Unusual admin session | High | Open
#1 | Suspicious email | Medium | Open
#2 | Outdated software | Low | Open
```

The [automated checks](../README.md#tests-and-demo) also exercised a missing ID, several undos in reverse order, invalid menu and field input, empty structures, and end-of-input.
