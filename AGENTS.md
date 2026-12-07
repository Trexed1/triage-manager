# Cyber Incident Desk project instructions

- Work only on the requested milestone. Keep changes within this project and preserve unrelated work, including the separate CS 240 File Integrity Checker.
- At the start of each task or session, read `HANDOFF.md`, `README.md`, and `docs/PLAN.md`, then inspect the relevant implementation files.
- Use straightforward C++17 that both students can explain. Keep incident operations and data structures separate from terminal input, output, and persistence. Use fictional incident data.
- Implement and meaningfully use a custom linked list, hash table, and stack for the prototype. The linked list orders active incidents, the hash table looks up records by ID, and the stack supports undo. Do not use `std::list`, `std::unordered_map`, or `std::stack` for those core implementations.
- Explain important operations, ownership, invariants, and time complexity. Distinguish expected or average hash lookup costs from worst-case costs, and state the assumptions behind any expected cost.
- Build and run meaningful checks after implementation changes. Report what ran, the results, and which checks were skipped and why. Keep the README build instructions and implemented-versus-planned status accurate.
- Run persistence tests and demos in isolated working directories. Preserve existing local session files and committed demo inputs.
- Update `HANDOFF.md` after every task involving project changes, including partial work or blockers. Record actual checks and keep about five recent entries as work accumulates.
- Distinguish completion of setup from completion of the build checkpoint in status documents. Base submission claims on verified behavior and confirmed Canvas requirements.

## MANUAL GIT WORKFLOW

The student types and runs **ALL** Git commands.

The agent must never execute Git commands itself, including read-only commands such as `git status`, `git diff`, and `git log`.

The agent must not perform Git actions through APIs, editor controls, scripts, or other tools as a substitute for the student running Git.

### Before every Git command

1. Explain what we are trying to accomplish.
2. Print the exact command in a copyable code block.
3. Explain each relevant argument and flag in plain English.
4. Explain what the command changes, or whether it is read-only.
5. Ask the student to run it in the repository terminal.
6. Wait for the student's actual output before giving the next dependent Git command.

Give one Git command at a time during interactive guidance. Do not present a large unexplained sequence.

Never claim a branch, commit, push, pull, or merge happened without evidence from the student's output or confirmation.

Use feature branches and review changes before merging into `main`. Guide the student through finding GitHub pages manually when needed. Do not rely only on deep links.

Do not recommend force pushes, destructive resets, or discarding work as routine fixes. Explain errors before proposing a recovery step.

These restrictions apply to Git. The agent may still edit authorized project files and run compiler or test commands.

## Submission PDF formatting

Prepare a submission PDF only when the student requests one or Canvas requires it for the current milestone. Use actual Times New Roman, 12-point font throughout, one-inch margins, single-spaced left-aligned paragraphs with modest paragraph spacing, and black text on white pages. Use ordinary paragraphs and accurate, direct student language. Omit running headers, footers, page numbers, a cover page, decorative elements, colored bars, and oversized headings. If the exact font is unavailable, report it before proceeding with any substitution. Inspect the rendered PDF for layout and clipping before delivery.
