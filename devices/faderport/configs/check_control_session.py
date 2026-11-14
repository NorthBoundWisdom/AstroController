#!/usr/bin/env python3
"""Exercise the JSON CLI without attaching to any MIDI endpoint."""

import argparse
import json
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MONITOR = ROOT / "build/swiftpm/debug/faderport-monitor"


def run_requests(options, requests):
    incoming = "\n".join(json.dumps(request) if isinstance(request, dict) else request for request in requests)
    result = subprocess.run(
        [MONITOR, "session", *options], input=incoming, text=True, capture_output=True, timeout=10, check=True
    )
    if result.stderr:
        raise AssertionError(result.stderr)
    return [json.loads(line) for line in result.stdout.splitlines()]


def simulated_session():
    replies = run_requests(
        ["--source", "simulation", "--mode", "Native", "--channel", "1"],
        [
            {"id": "start", "op": "status"},
            {"id": "unknown", "op": "recall", "args": ["8192"]},
            {"id": "button", "op": "act", "args": ["button", "94", "true"]},
            {"id": "foot", "op": "act", "args": ["foot", "true"]},
            {"id": "touch", "op": "act", "args": ["touch", "true"]},
            {"id": "touched", "op": "recall", "args": ["8192"]},
            {"id": "fader", "op": "act", "args": ["fader", "9000"]},
            {"id": "release", "op": "act", "args": ["touch", "false"]},
            {"id": "recall", "op": "recall", "args": ["8192"]},
            {"id": "repeatRecall", "op": "recall", "args": ["8192"]},
            {"id": "nearRecall", "op": "recall", "args": ["8250"]},
            {"id": "display", "op": "display", "args": ["led", "94", "on"]},
            {"id": "same", "op": "display", "args": ["led", "94", "on"]},
            {"id": "rgb", "op": "display", "args": ["rgb", "5", "red", "127"]},
            {"id": "invalid", "op": "display", "args": ["rgb", "94", "red", "127"]},
            "x" * 8193,
            "bad JSON",
            {"id": "events", "op": "events", "after": 0},
            {"id": "end", "op": "status"},
        ],
    )
    assert len(replies) == 19, replies
    indexed = {reply["id"]: reply for reply in replies if "id" in reply}
    assert indexed["start"]["result"]["source"] == "simulation", indexed["start"]
    assert indexed["unknown"]["error"] == {"code": "recallRefused", "message": "contactUnknown"}
    assert indexed["touched"]["error"] == {"code": "recallRefused", "message": "touched"}
    assert indexed["recall"]["ok"], indexed["recall"]
    assert indexed["repeatRecall"]["result"] == {"state": "suppressed", "reason": "duplicateTarget"}
    assert indexed["nearRecall"]["result"] == {"state": "suppressed", "reason": "withinDeadband"}
    assert indexed["display"]["result"]["state"] == "queued" and indexed["same"]["result"]["state"] == "alreadyAccepted"
    assert indexed["rgb"]["result"]["state"] == "queued"
    assert indexed["invalid"]["error"]["code"] == "invalidArguments", indexed["invalid"]
    assert all(r["error"]["code"] == "invalidRequest" for r in replies if "id" not in r)
    events = indexed["events"]["result"]["entries"]
    assert [e["bytes"] for e in events if e["kind"] == "input"] == [
        [0x90, 94, 127],
        [0x90, 102, 127],
        [0x90, 104, 127],
        [0xE0, 9000 & 0x7F, (9000 >> 7) & 0x7F],
        [0x90, 104, 0],
    ], events
    assert [e["bytes"] for e in events if e.get("outcome") == "accepted"] == [
        [0xE0, 0, 64],
        [0x90, 94, 127],
        [0x91, 5, 127],
    ], events
    assert indexed["end"]["result"]["faderPosition"] == 8192, indexed["end"]


def hardware_session_without_endpoints():
    listed = json.loads(subprocess.check_output([MONITOR, "list", "--json"], text=True, timeout=10))
    used = {source["uniqueID"] for source in listed["sources"]}
    missing_id = next(i for i in range(-(2**31), -(2**31) + len(used) + 1) if i not in used)
    replies = run_requests(
        ["--source", "hardware", "--mode", "Native", "--channel", "1", "--input", str(missing_id)],
        [
            {"id": "status", "op": "status"},
            {"id": "act", "op": "act", "args": ["button", "94", "true"]},
            {"id": "recall", "op": "recall", "args": ["8192"]},
            {"id": "display", "op": "display", "args": ["led", "94", "on"]},
            {"id": "events", "op": "events"},
            {"id": "quit", "op": "quit"},
        ],
    )
    state, act, recall, display, events, quit_reply = replies
    assert state["result"]["source"] == "hardware" and not state["result"]["connected"], state
    assert not state["result"]["displayWrite"] and "faderPosition" not in state["result"], state
    assert act["error"]["code"] == recall["error"]["code"] == "simulationOnly", replies
    assert display["error"]["code"] == "displayUnavailable", display
    assert events["result"]["entries"] == [] and quit_reply["ok"], replies


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--coremidi", action="store_true", help="Also test the hardware command guards without binding an endpoint."
    )
    arguments = parser.parse_args()
    simulated_session()
    if arguments.coremidi:
        hardware_session_without_endpoints()
    print("Control session JSON checks passed.")
