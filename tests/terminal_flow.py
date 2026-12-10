import resource
import signal
import subprocess
import sys
import tempfile
from pathlib import Path


def launch(binary, directory, input_text, **options):
    return subprocess.run(
        [binary], cwd=directory, input=input_text, capture_output=True, text=True, timeout=10, **options
    )


def run_terminal(binary, directory, input_text):
    result = launch(binary, directory, input_text)
    assert result.returncode == 0, f"Exit code {result.returncode}\n{result.stderr}"
    assert not result.stderr, result.stderr
    assert result.stdout.endswith("Goodbye.\n"), result.stdout
    return result.stdout


def listing_ids(output):
    return [int(row.split()[0][1:]) for row in output.splitlines() if row.startswith("#")]


def check_demo(binary, directory):
    demo = Path(__file__).resolve().parents[1] / "examples" / "checkpoint-input.txt"
    output = run_terminal(binary, directory, demo.read_text(encoding="utf-8"))
    rows = [line for line in output.splitlines() if line.startswith("#")]
    assert listing_ids(output) == [3, 4, 5, 1, 2, 3, 5, 1, 2, 3, 4, 5, 1, 2], rows
    assert "#4 | Failed admin logins | High | Open" in rows
    assert "Title: Failed admin logins\nAffected device or IP: server-test" in output
    assert "Incident #4 marked Resolved." in output and "Status: Resolved" in output
    assert "Restored incident #4 to In Progress." in output
    assert "#4 | Failed admin logins | High | In Progress" in rows


def check_invalid_input(binary, directory):
    lines = [
        "2", "5",                                     # Empty active list and history
        "hello", "13", "1.0",                         # Invalid menu choices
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
        "7", "5", "7", "0", "4",                      # Invalid filter criteria
        "5", "5", "2", "6", "",                       # Undo once, then exit
    ]
    output = run_terminal(binary, directory, "\n".join(lines))
    assert output.count("Invalid input.") == 10, output
    assert output.count("This field is required.") == 3, output
    assert output.count("Incident #42 was not found.") == 2, output
    assert output.count("Added incident #1.") == 1 and "Added incident #2." not in output
    assert "No active incidents." in output
    assert output.count("No status changes to undo.") == 2, output
    assert "Incident #1 is already In Progress." in output
    assert output.count("Restored incident #1 to Open.") == 1, output
    assert "#1 | Report with spaces | High | Open" in output


def check_eof(binary, directory):
    data = directory / "incidents.txt"
    run_terminal(binary, directory, "")
    output = run_terminal(binary, directory, "1\nPartial report\n")
    assert "Added incident" not in output
    assert not data.exists(), "EOF before a valid add should leave a missing file alone"
    run_terminal(binary, directory, "9\n6\n")
    assert data.read_bytes() == b"CYBER_INCIDENT_DESK 1\n0\n"
    assert "No active incidents." in run_terminal(binary, directory, "2\n6\n")
    output = run_terminal(binary, directory, "1\nReport\nws-01\n2\nEvidence\n4\n1\n")
    assert "Added incident #1." in output and "marked" not in output
    assert "Saved incidents to incidents.txt." in output
    restored = run_terminal(binary, directory, "2\n5\n6\n")
    assert "#1 | Report | High | Open" in restored
    assert "No status changes to undo." in restored


def check_save_and_restart(binary, directory):
    title = r'Reported "login" | alert \ east'
    device = r'asset "lab" | ws-01 \ desk'
    note = r'Look at "sign-in" | ticket \ notes'
    setup = f"1\n{title}\n{device}\n2\n{note}\n"
    setup += "1\nSecond High\nws-02\n2\nReview started\n1\nThird High\nws-03\n2\nReview complete\n"
    output = run_terminal(binary, directory, setup + "4\n1\n2\n9\n5\n4\n2\n2\n4\n3\n3\n6\n")
    assert output.count("Saved incidents to incidents.txt.") == 2, output
    assert "Restored incident #1 to Open." in output, "Saving cleared the current undo history"
    data = directory / "incidents.txt"
    original = data.read_bytes()
    assert original.startswith(b"CYBER_INCIDENT_DESK 1\n3\n")

    before = data.stat()
    read_only = run_terminal(binary, directory, "2\n3\n1\n3\n3\n5\n7\n2\n3\n8\n6\n")
    assert listing_ids(read_only) == [1, 2, 3], read_only
    assert f"Incident #1\nTitle: {title}\nAffected device or IP: {device}\nSeverity: High\nStatus: Open\nDescription: {note}\n" in read_only
    assert "#2 | Second High | High | In Progress" in read_only
    assert "Incident #3\nTitle: Third High\nAffected device or IP: ws-03\nSeverity: High\nStatus: Resolved\nDescription: Review complete\n" in read_only
    assert "No status changes to undo." in read_only
    assert "Total incidents: 3\nOpen: 1\nIn Progress: 1\nResolved: 1\nActive: 2" in read_only
    assert data.read_bytes() == original and data.stat().st_ino == before.st_ino

    new_report = run_terminal(binary, directory, "1\nAfter restart\nws-04\n4\nNew case\n6\n")
    assert "Added incident #4." in new_report
    assert run_terminal(binary, directory, "2\n6\n").count("#4 | After restart | Low | Open") == 1


def check_filters_and_summary(binary, directory):
    lines = [
        "8", "7", "0", "0",                           # Empty counts and empty filter
        "1", "First High", "ws-01", "2", "Review",
        "1", "Low report", "ws-02", "4", "Update",
        "1", "Second High", "ws-03", "2", "Review",
        "4", "3", "3", "4", "1", "2",                   # Resolve #3, then start #1
        "7", "2", "0", "7", "0", "3", "7", "2", "3",    # Severity, status, and combined
        "7", "4", "3", "7", "0", "0",                   # No match and All/All
        "8", "5", "8", "2", "6", "",                   # Counts before and after undo
    ]
    output = run_terminal(binary, directory, "\n".join(lines))
    assert listing_ids(output) == [1, 3, 3, 3, 1, 2, 3, 1, 2], output
    assert output.count("No incidents match those filters.") == 2
    assert "Total incidents: 0\nOpen: 0\nIn Progress: 0\nResolved: 0\nActive: 0" in output
    assert "Total incidents: 3\nOpen: 1\nIn Progress: 1\nResolved: 1\nActive: 2" in output
    assert "Restored incident #1 to Open." in output
    assert "Total incidents: 3\nOpen: 2\nIn Progress: 0\nResolved: 1\nActive: 2" in output
    assert "Critical: 0\nHigh: 2\nMedium: 0\nLow: 1" in output


def check_rejected_files(binary, directory):
    data = directory / "incidents.txt"
    header = "CYBER_INCIDENT_DESK 1\n"
    record = '1 2 1 "Report" "ws-01" "Review"\n'
    cases = (
        ("CYBER_INCIDENT_DESK 2\n0\n", "unsupported save format"),
        (header + "-1\n", "incident count"),
        (header + "2\n" + record * 2, "Duplicate or invalid incident ID"),
        (header + "1\n" + record.replace("1 2 1", "0 2 1"), "Duplicate or invalid incident ID"),
        (header + "1\n" + record.replace("1 2 1", "1 9 1"), "Invalid severity or status"),
        (header + "1\n" + record.replace("1 2 1", "1 2 9"), "Invalid severity or status"),
        (header + "1\n" + record.replace('"Review"', '"  "'), "Missing or invalid text"),
        (header + "1\n" + record.replace('"Report"', 'Report'), "Malformed incident record"),
        (header + "1\n" + record.replace('"Report" ', '"Report"'), "Malformed incident record"),
        (header + "1\n" + record[:-2], "Malformed incident record"),
        (header + "2\n" + record, "Incomplete save file"),
        (header + "0\n" + record, "Unexpected data"),
    )
    for contents, message in cases:
        data.write_text(contents, encoding="utf-8")
        result = launch(binary, directory, "6\n")
        assert result.returncode == 1 and message in result.stderr, result.stderr
        assert "Add incident" not in result.stdout
        assert data.read_text(encoding="utf-8") == contents
    data.unlink()
    data.mkdir()
    result = launch(binary, directory, "6\n")
    assert result.returncode == 1 and "must be a regular file" in result.stderr
    assert data.is_dir()
    assert not list(directory.glob("incidents.txt.tmp.*"))


def limit_save_size():
    signal.signal(signal.SIGXFSZ, signal.SIG_IGN)
    resource.setrlimit(resource.RLIMIT_FSIZE, (8, 8))


def check_failed_saves(binary, directory):
    data = directory / "incidents.txt"
    run_terminal(binary, directory, "1\nPrevious record\nws-01\n2\nEvidence\n6\n")
    original = data.read_bytes()

    # The child can read the old file, but its temporary save is too large to write.
    retry = launch(binary, directory, "4\n1\n3\n6\n1\n2\n", preexec_fn=limit_save_size)
    assert retry.returncode == 0, retry.stderr
    assert retry.stdout.count("Save failed (1 Retry") == 2, retry.stdout
    assert "Exited without saving." in retry.stdout
    assert "Could not finish writing the temporary save file." in retry.stderr
    assert data.read_bytes() == original

    eof = launch(binary, directory, "4\n1\n3\n", preexec_fn=limit_save_size)
    assert eof.returncode == 1 and "Input ended with unsaved changes." in eof.stderr, eof.stderr
    assert "Save failed (1 Retry" not in eof.stdout
    assert data.read_bytes() == original
    assert not list(directory.glob("incidents.txt.tmp.*"))


def check_network_features(binary, directory):
    examples = Path(__file__).resolve().parents[1] / "examples"
    network = directory / "network.txt"

    # Without a network file, the graph options explain what is missing and the rest still work.
    output = run_terminal(binary, directory, "10\n11\n12\n6\n")
    assert "No incidents recorded." in output
    assert output.count("No network map loaded. Place network.txt in the working directory and restart.") == 2

    network.write_text((examples / "network.txt").read_text(encoding="utf-8"), encoding="utf-8")
    lines = [
        "1", "Ransomware", "ws-07", "1", "Files renamed",
        "1", "Admin logins", "server-test", "2", "Failed attempts",
        "1", "Session", "ws-15", "2", "Review",
        "1", "Second ransomware alert", "ws-07", "3", "Follow-up",
        "1", "Printer", "printer-9", "4", "Not on the map",
        "4", "3", "3",                                  # Resolve #3 so blast radius skips it
        "10",                                           # Devices A-Z from the AVL tree
        "11", "1", "2",                                 # Blast radius from #1 within 2 hops
        "11", "1", "1",                                 # Within 1 hop
        "11", "42",                                     # Missing incident
        "11", "5",                                      # Device not on the map
        "11", "1", "9",                                 # Invalid hop count
        "12", "ws-07", "dc-01",                         # Cheapest path
        "12", "dc-01", "dc-01",                         # Same device
        "12", "ws-07", "dc-99",                         # Unknown target
        "12", " ",                                      # Blank device
        "6",
    ]
    output = run_terminal(binary, directory, "\n".join(lines) + "\n")
    assert ("Incidents by device (A-Z)\nprinter-9 | #5\nserver-test | #2\nws-07 | #1, #4\nws-15 | #3\n"
            "Device tree: 4 devices, height 3") in output, output
    assert ("Blast radius from ws-07 (incident #1), up to 2 hops\n0 hops: ws-07 | active #1, #4\n"
            "1 hop: core-switch | no active incidents\n2 hops: ws-15 | no active incidents\n"
            "2 hops: ws-22 | no active incidents\n2 hops: mail-gw | no active incidents\n"
            "2 hops: vpn-gw | no active incidents\n2 hops: server-test | active #2\n"
            "2 hops: file-srv | no active incidents\n2 hops: dc-01 | no active incidents\n") in output, output
    assert ("Blast radius from ws-07 (incident #1), up to 1 hop\n0 hops: ws-07 | active #1, #4\n"
            "1 hop: core-switch | no active incidents\n\n") in output, output
    assert "Incident #42 was not found." in output
    assert "Device printer-9 is not on the network map." in output
    assert output.count("Invalid input.") == 1
    assert "Cheapest path (cost 6, 3 links): ws-07 -> core-switch -> server-test -> dc-01" in output
    assert "Cheapest path (cost 0, 0 links): dc-01" in output
    assert "Device dc-99 is not on the network map." in output
    assert "A device name is required." in output

    # The device index is rebuilt from the saved records after a restart.
    restarted = run_terminal(binary, directory, "10\n8\n6\n")
    assert "ws-07 | #1, #4\nws-15 | #3\nDevice tree: 4 devices, height 3" in restarted, restarted
    assert "Hash table: 5 records in 17 buckets (load factor 0.29)" in restarted, restarted

    # A malformed network file stops startup, names the file, and is left untouched.
    for contents, message in (
        ("CYBER_NETWORK 2\n", "unsupported network format"),
        ('CYBER_NETWORK 1\n"a" "b"\n', "Malformed network link 1"),
        ('CYBER_NETWORK 1\n"a" "b" 1\n"a" "a" 1\n', "Invalid network link 2: a device cannot link to itself."),
        ('CYBER_NETWORK 1\n"a" "b" 0\n', "cost must be from 1 to 1000"),
        ('CYBER_NETWORK 1\n"a" "b" 1 extra\n', "Extra fields in network link 1"),
    ):
        network.write_text(contents, encoding="utf-8")
        result = launch(binary, directory, "6\n")
        assert result.returncode == 1 and message in result.stderr and "(network.txt)" in result.stderr, result.stderr
        assert "Add incident" not in result.stdout
        assert network.read_text(encoding="utf-8") == contents


if __name__ == "__main__":
    executable = Path(sys.argv[1]).resolve()
    checks = (check_demo, check_invalid_input, check_eof, check_save_and_restart,
              check_filters_and_summary, check_rejected_files, check_failed_saves, check_network_features)
    for check in checks:
        with tempfile.TemporaryDirectory(prefix="incident-desk-test-") as directory:
            check(executable, Path(directory))
    print(f"{len(checks)} terminal test groups passed.")
