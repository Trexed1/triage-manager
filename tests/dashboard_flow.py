"""Starts the real dashboard program in a temporary folder and checks every route.

Usage: python3 tests/dashboard_flow.py ./build/incident_dashboard
"""
import http.client
import json
import shutil
import subprocess
import sys
import tempfile
import urllib.parse
from pathlib import Path

EXAMPLES = Path(__file__).resolve().parents[1] / "examples"


class Dashboard:
    """Runs the dashboard on a port the operating system chooses and talks to it."""

    def __init__(self, binary, directory):
        self.process = subprocess.Popen([str(binary), "0"], cwd=directory, stdout=subprocess.PIPE,
                                        stderr=subprocess.PIPE, text=True)
        line = self.process.stdout.readline()
        assert "dashboard is running at http://127.0.0.1:" in line, line + self.process.stderr.read()
        self.port = int(line.rsplit(":", 1)[1].strip().rstrip("/"))

    def request(self, method, path, fields=None, headers=None):
        connection = http.client.HTTPConnection("127.0.0.1", self.port, timeout=5)
        body = urllib.parse.urlencode(fields) if fields is not None else None
        sent = {"X-Dashboard": "1"} if method == "POST" else {}
        if body is not None:
            sent["Content-Type"] = "application/x-www-form-urlencoded"
        sent.update(headers or {})
        connection.request(method, path, body=body, headers=sent)
        response = connection.getresponse()
        text = response.read().decode("utf-8")
        connection.close()
        return response.status, text

    def get(self, path):
        status, text = self.request("GET", path)
        return status, json.loads(text)

    def post(self, path, fields):
        status, text = self.request("POST", path, fields)
        return status, json.loads(text)

    def stop(self):
        self.process.terminate()
        self.process.wait(timeout=5)


def active_ids(state):
    return [incident["id"] for incident in state["active"]]


def check_dashboard(binary, directory):
    shutil.copy(EXAMPLES / "network.txt", directory / "network.txt")
    app = Dashboard(binary, directory)
    try:
        status, page = app.request("GET", "/")
        assert status == 200 and "<title>Cyber Incident Desk</title>" in page

        status, state = app.get("/api/state")
        assert status == 200 and state["summary"]["total"] == 0 and state["active"] == []
        assert state["network"][:3] == ["core-switch", "dc-01", "file-srv"], state["network"]

        reports = [
            ("Suspicious email", "mailbox-test", 3), ("Outdated software", "ws-22", 4),
            ("Suspected ransomware", "ws-07", 1), ("Failed admin logins", "server-test", 2),
            ("Unusual admin session", "ws-15", 2),
        ]
        for number, (title, device, severity) in enumerate(reports, start=1):
            status, data = app.post("/api/add", {"title": title, "device": device, "severity": severity,
                                                 "description": "Fictional note"})
            assert status == 200 and data["incident"]["id"] == number and data["saved"] is True, data

        status, state = app.get("/api/state")
        assert active_ids(state) == [3, 4, 5, 1, 2], "Linked-list order"
        assert state["summary"]["total"] == 5 and state["summary"]["buckets"] == 17
        assert [entry["device"] for entry in state["devices"]] == [
            "mailbox-test", "server-test", "ws-07", "ws-15", "ws-22"] and state["deviceTreeHeight"] == 3

        status, data = app.get("/api/incident?id=4")
        assert status == 200 and data["incident"]["title"] == "Failed admin logins"
        assert app.get("/api/incident?id=42") == (404, {"error": "Incident #42 was not found."})

        assert app.post("/api/status", {"id": 4, "status": 2})[0] == 200
        assert app.post("/api/status", {"id": 4, "status": 3})[0] == 200
        assert 4 not in active_ids(app.get("/api/state")[1])
        status, data = app.post("/api/status", {"id": 4, "status": 3})
        assert status == 400 and data["error"] == "Incident #4 is already Resolved."
        status, data = app.post("/api/undo", {})
        assert status == 200 and data["incident"]["status"] == "In Progress"
        assert active_ids(app.get("/api/state")[1]) == [3, 4, 5, 1, 2], "Undo restores list position"

        assert app.post("/api/status", {"id": 2, "status": 3})[0] == 200
        status, data = app.get("/api/filter?severity=0&status=3")
        assert [incident["id"] for incident in data["incidents"]] == [2]
        status, data = app.get("/api/filter?severity=2&status=0")
        assert [incident["id"] for incident in data["incidents"]] == [4, 5]

        status, data = app.get("/api/blast?id=3&hops=2")
        assert status == 200 and data["from"] == "ws-07"
        reached = {entry["device"]: (entry["hops"], entry["active"]) for entry in data["devices"]}
        assert reached["ws-07"] == (0, [3]) and reached["core-switch"] == (1, [])
        assert reached["ws-15"] == (2, [5]) and reached["server-test"] == (2, [4])
        assert reached["ws-22"] == (2, []), "Resolved #2 is not active"

        status, data = app.get("/api/path?from=ws-07&to=dc-01")
        assert status == 200 and data == {"cost": 6, "devices": ["ws-07", "core-switch", "server-test", "dc-01"]}
        assert app.get("/api/path?from=ws-07&to=dc-99")[0] == 400
        assert app.get("/api/blast?id=1&hops=9")[0] == 400

        # Invalid input and the safety checks.
        status, data = app.post("/api/add", {"title": " ", "device": "ws-01", "severity": 2, "description": "x"})
        assert status == 400 and "required" in data["error"]
        status, text = app.request("POST", "/api/undo", {}, headers={"X-Dashboard": "0"})
        assert status == 403, "A change without the dashboard header must be refused"
        status, text = app.request("GET", "/api/state", headers={"Host": "evil.example:80"})
        assert status == 403, "Requests for another host name must be refused"
        assert app.request("GET", "/missing")[0] == 404
        assert app.request("DELETE", "/api/state")[0] == 405

        # Text with quotes, backslashes, and symbols survives the round trip.
        tricky = 'Quote " slash \\ <b>tag</b> & %'
        status, data = app.post("/api/add", {"title": tricky, "device": "ws-99", "severity": 4, "description": tricky})
        assert status == 200 and data["incident"]["title"] == tricky
    finally:
        app.stop()

    # Saved after each change: a restart sees the records but has no undo history.
    saved = (directory / "incidents.txt").read_text(encoding="utf-8")
    assert saved.startswith("CYBER_INCIDENT_DESK 1\n6\n"), saved
    app = Dashboard(binary, directory)
    try:
        status, state = app.get("/api/state")
        assert active_ids(state) == [3, 4, 5, 1, 6]
        assert app.post("/api/undo", {}) == (400, {"error": "No status changes to undo."})
    finally:
        app.stop()


def check_without_network(binary, directory):
    app = Dashboard(binary, directory)
    try:
        status, data = app.get("/api/path?from=a&to=b")
        assert status == 400 and "No network map loaded" in data["error"]
        assert app.get("/api/state")[1]["network"] == []
    finally:
        app.stop()

    (directory / "network.txt").write_text('CYBER_NETWORK 1\n"a" "a" 1\n', encoding="utf-8")
    result = subprocess.run([str(binary), "0"], cwd=directory, capture_output=True, text=True, timeout=10)
    assert result.returncode == 1 and "(network.txt)" in result.stderr, result.stderr


if __name__ == "__main__":
    executable = Path(sys.argv[1]).resolve()
    checks = (check_dashboard, check_without_network)
    for check in checks:
        with tempfile.TemporaryDirectory(prefix="incident-dashboard-test-") as folder:
            check(executable, Path(folder))
    print(f"{len(checks)} dashboard test groups passed.")
