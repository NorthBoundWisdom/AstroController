#!/usr/bin/env python3
"""Exercise the isolated JSONL CLI without hardware, a GUI, or a MIDI service."""

from __future__ import annotations

import json
import os
import subprocess
import sys
from pathlib import Path


def run(executable: Path, *args: str, data: str = "") -> list[dict]:
    result = subprocess.run(
        [str(executable), *args],
        input=data,
        env={**os.environ, "QT_QPA_PLATFORM": "no-gui-plugin"},
        text=True,
        encoding="utf-8",
        capture_output=True,
        timeout=75,
        check=False,
    )
    if result.returncode:
        raise RuntimeError(
            f"astro-mock {args} exited {result.returncode} (0x{result.returncode & 0xffffffff:08x}) "
            f"after {len(result.stdout.splitlines())} replies: {result.stderr} {result.stdout[-512:]}"
        )
    return [json.loads(line) for line in result.stdout.splitlines()]


def verify_native_power_cycles(executable: Path) -> None:
    # Exercise complete worker teardown and reactivation within ONE process.
    # Leave stdin at EOF so normal cleanup is tested without a shutdown command.
    device = "faderport"
    sequence = [True, False, True, False]
    data = "".join(
        json.dumps({"op": "power", "device": device, "on": on}) + "\n" for on in sequence
    )
    replies = run(executable, "serve", data=data)
    assert len(replies) == len(sequence), f"EOF after {len(replies)} of {len(sequence)} power replies"
    assert replies[0]["instance"] and len({row["instance"] for row in replies}) == 1
    for i, (row, on) in enumerate(zip(replies, sequence)):
        assert row["ok"], f"native cycle {i // 2 + 1} on={on}: {row.get('error')}"
        assert row["source"] == "simulation" and not row["local"] and row["device"] == device
        assert row["powered"] is on and row["online"] is on, f"native power step {i + 1}"


def verify(executable: Path) -> None:
    requests: list[dict | str] = [
        {"op": "list"},
        {"op": "power", "device": "faderport", "on": True},
        {"op": "fader", "device": "faderport", "index": 0, "value": 0.75},
        {"op": "button", "device": "faderport", "id": "button.94", "pressed": True},
        {"op": "power", "device": "xtouch-one", "on": True},
        {"op": "encoder", "device": "xtouch-one", "index": 0, "delta": 1},
        {"op": "state", "device": "faderport"},
        {"op": "power", "device": "mirabox-m18", "on": True},
        {"op": "button", "device": "mirabox-m18", "id": "lcd.1", "pressed": True},
        {"op": "power", "device": "faderport", "on": False},
    ]
    invalid = [
        "{",
        "x" * 8193,
        {"op": "hardware"},
        {"op": "power", "device": "unknown", "on": True},
        {"op": "power", "device": "faderport", "on": 1},
        {"op": "fader", "device": "faderport", "index": 0, "value": 0},
        {"op": "fader", "device": "xtouch-one", "index": 1, "value": 0},
        {"op": "fader", "device": "xtouch-one", "index": 0, "value": 2},
        {"op": "button", "device": "xtouch-one", "id": "missing", "pressed": True},
        {"op": "encoder", "device": "xtouch-one", "index": 0, "delta": 0.5},
        {"op": "encoder", "device": "xtouch-one", "index": 0, "delta": 64},
    ]
    lines = requests + invalid + [{"op": "list"}, {"op": "shutdown"}, {"op": "list"}]
    data = "".join((item if isinstance(item, str) else json.dumps(item)) + "\n" for item in lines)
    replies = run(executable, "serve", "--local", data=data)
    assert len(replies) == len(lines) - 1, "shutdown must stop processing"
    assert all(row["source"] == "simulation" and row["local"] for row in replies)
    assert len({row["instance"] for row in replies}) == 1
    assert all(row["ok"] for row in replies[:len(requests)]), replies[:len(requests)]
    assert all(not row["ok"] and row["error"] for row in replies[len(requests):-2])
    assert all(row["ok"] for row in replies[-2:])
    assert len(replies[0]["devices"]) == 6
    assert not any(row["powered"] for row in replies[0]["devices"])
    assert replies[2]["state"]["faderPosition"] == 0.75
    assert replies[5]["state"]["encoderRing"] > 0
    assert replies[6]["state"]["faderPosition"] == 0.75
    assert any(row["id"] == "button.94" and row["pressed"] for row in replies[6]["state"]["buttons"])
    assert replies[8]["state"]["keys"][0]["pressed"]
    rows = replies[-2]["devices"]
    assert {row["id"] for row in rows if row["powered"]} == {"xtouch-one", "mirabox-m18"}
    assert not any(row["online"] or row["portName"] for row in rows)
    assert run(executable, "serve", "--local", data='{"op":"list"}')[0]["ok"], "EOF without newline"
    report, = run(executable, "self-test", "--local")
    assert report["ok"] and report["local"] and report["stage"] == "complete"
    assert "midiInput" not in report["checks"]
    if os.environ.get("ASTRO_TEST_MOCK_MIDI") == "1":
        report, = run(executable, "self-test")
        assert report["ok"] and not report["local"]
        assert {"discovery", "midiInput", "ledFeedback", "removal"} <= set(report["checks"])
        verify_native_power_cycles(executable)
    print("[CLI-IT] astro-mock JSONL and self-test passed")


if __name__ == "__main__":
    verify(Path(sys.argv[1]).resolve())
