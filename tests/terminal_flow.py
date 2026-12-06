import subprocess
import sys
from pathlib import Path


def run_terminal(binary, input_text):
    result = subprocess.run(
        [binary], input=input_text, capture_output=True, text=True, timeout=10
    )
    assert result.returncode == 0, f"Exit code {result.returncode}\n{result.stderr}"
    assert not result.stderr, result.stderr
    assert result.stdout.endswith("Goodbye.\n"), result.stdout
    return result.stdout


def check_demo(binary):
    demo = Path(__file__).resolve().parents[1] / "examples" / "checkpoint-input.txt"
    output = run_terminal(binary, demo.read_text(encoding="utf-8"))
    rows = [line for line in output.splitlines() if line.startswith("#")]
    ids = [int(row.split()[0][1:]) for row in rows]
    assert ids == [3, 4, 5, 1, 2, 3, 5, 1, 2, 3, 4, 5, 1, 2], rows
    assert "#4 | Failed admin logins | High | Open" in rows
    assert "Title: Failed admin logins\nAffected device or IP: server-test" in output
    assert "Incident #4 marked Resolved." in output and "Status: Resolved" in output
    assert "Restored incident #4 to In Progress." in output
    assert "#4 | Failed admin logins | High | In Progress" in rows


def check_invalid_input(binary):
    lines = [
        "2", "5",                                     # Empty active list and history
        "hello", "7", "1.0",                          # Invalid menu choices
        "3", "1abc", "3", "2147483648", "3", "0",     # Invalid IDs
        "3", "42",                                    # Missing ID
        "1", " ",                                     # Blank title
        "1", "Report with spaces", "\t",              # Blank device
        "1", "Report with spaces", "ws-01", "5",      # Invalid severity
        "1", "Report with spaces", "ws-01", "2", " ", # Blank evidence note
        "1", "Report with spaces", "ws-01", "2", "Evidence with spaces",
        "4", "1", "2",                                # Valid status change
        "4", "1", "7",                                # Invalid status
        "4", "1", "2",                                # Unchanged status
        "4", "42", "3",                               # Missing ID
        "5", "5", "2", "6", "",                       # Undo once, then exit
    ]
    output = run_terminal(binary, "\n".join(lines))
    assert output.count("Invalid input.") == 8, output
    assert output.count("This field is required.") == 3, output
    assert output.count("Incident #42 was not found.") == 2, output
    assert output.count("Added incident #1.") == 1 and "Added incident #2." not in output
    assert "No active incidents." in output
    assert output.count("No status changes to undo.") == 2, output
    assert "Incident #1 is already In Progress." in output
    assert output.count("Restored incident #1 to Open.") == 1, output
    assert "#1 | Report with spaces | High | Open" in output


def check_eof(binary):
    run_terminal(binary, "")
    output = run_terminal(binary, "1\nPartial report\n")
    assert "Added incident" not in output
    output = run_terminal(binary, "1\nReport\nws-01\n2\nEvidence\n4\n1\n")
    assert "Added incident #1." in output and "marked" not in output


if __name__ == "__main__":
    executable = sys.argv[1]
    check_demo(executable)
    check_invalid_input(executable)
    check_eof(executable)
    print("Terminal demo, invalid input, and EOF checks passed.")
