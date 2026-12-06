# Planned verification examples

Setup is complete and the build checkpoint is pending. These cases describe expected prototype behavior and await implementation and verification.

1. **Mixed severity.** Add a suspicious email (Medium), outdated software (Low), suspected ransomware (Critical), and repeated failed administrator logins (High), in that order. The active list should show ransomware, failed logins, email, and outdated software.
2. **Equal severity.** Add a second High incident with a different title. The first High incident should still appear before it. Resolve the first High incident and undo the resolution. The original order should return.
3. **ID lookup.** Find an ID assigned to one of the fictional incidents. Check that the record matches its title, device or IP, severity, status, and note. Look up an unused ID and expect a clear missing-record message.
4. **Resolve and undo.** Move an Open incident to In Progress, then resolve it. Check that it leaves the active list and that looking it up returns Resolved. Undo once and expect its status to return to In Progress and its priority position to be restored.
5. **Undo in reverse order.** In a fresh run, change incident A from Open to In Progress, then change incident B from Open to Resolved. The first undo should restore B to Open and return it to the active list. The next undo should restore A to Open.
6. **Invalid input.** Enter a nonnumeric menu choice and an out-of-range number. Expect the menu to recover. Try changing a missing ID, choosing an invalid status, and setting a record to its current status after one valid change. The next undo should still reverse that valid change.
7. **Empty structures.** In a fresh run, list active incidents and then try undo. Expect messages for the empty list and empty undo history, and verify the program can still exit cleanly.
