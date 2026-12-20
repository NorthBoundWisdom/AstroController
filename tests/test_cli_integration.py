#!/usr/bin/env python3
"""End-to-end CLI integration test suite for astro-surface, astro-monitor, and astro-review.

SAFETY INVARIANT:
  This test suite NEVER sends MIDI bytes to physical hardware.
  All monitor probes/sessions run against deterministic --loopback virtual endpoints,
  and all MCP server tests communicate strictly over stdin/stdout pipes.
"""

from __future__ import annotations

import argparse
import json
import os
import subprocess
import sys
import tempfile
from pathlib import Path
from typing import Any


DEVICES: list[dict[str, Any]] = [
    {
        "id": "faderport",
        "control_id": "fader",
        "encoding": "scalar",
        "value": 8192,
    },
    {
        "id": "xtouch-one",
        "control_id": "fader",
        "encoding": "scalar",
        "value": 4096,
    },
    {
        "id": "xtouch-compact",
        "control_id": "a.fader.1",
        "encoding": "scalar",
        "value": 64,
    },
    {
        "id": "bcr2000",
        "control_id": "pushEncoder.1.1",
        "encoding": "scalar",
        "value": 72,
    },
    {
        "id": "command8",
        "control_id": "fader.1",
        "encoding": "scalar",
        "value": 512,
    },
]


def locate_binary(build_dir: Path, configuration: str, name: str) -> Path:
    exe_suffix = ".exe" if os.name == "nt" else ""
    binary_name = f"{name}{exe_suffix}"
    candidates = [
        build_dir / "bin" / binary_name,
        build_dir / "bin" / configuration / binary_name,
        build_dir / "apps" / "cli" / binary_name,
        build_dir / "apps" / "cli" / configuration / binary_name,
        build_dir / configuration / binary_name,
        build_dir / binary_name,
    ]
    for path in candidates:
        if path.is_file():
            return path
    raise FileNotFoundError(
        f"Could not locate CLI binary '{binary_name}' under {build_dir} "
        f"(checked: {', '.join(str(p) for p in candidates)})"
    )


class JsonLineProcess:
    """Line-delimited JSON pipe client for astro-surface and astro-monitor session."""

    def __init__(self, cmd: list[str], timeout_sec: float = 10.0) -> None:
        self._cmd = cmd
        self._timeout = timeout_sec
        self._proc = subprocess.Popen(
            cmd,
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True,
            encoding="utf-8",
            bufsize=1,
        )

    def send_only(self, payload: dict[str, Any]) -> None:
        assert self._proc.stdin is not None
        self._proc.stdin.write(json.dumps(payload, separators=(",", ":")) + "\n")
        self._proc.stdin.flush()

    def request(self, payload: dict[str, Any]) -> dict[str, Any]:
        self.send_only(payload)
        assert self._proc.stdout is not None
        line = self._proc.stdout.readline()
        if not line:
            stderr_text = self._proc.stderr.read() if self._proc.stderr else ""
            raise RuntimeError(
                f"Process exited prematurely while awaiting JSON response for {payload!r}. "
                f"cmd={self._cmd} stderr={stderr_text!r}"
            )
        return json.loads(line)

    def close(self) -> tuple[int, str]:
        if self._proc.stdin:
            try:
                self._proc.stdin.close()
            except OSError:
                pass
        try:
            self._proc.wait(timeout=self._timeout)
        except subprocess.TimeoutExpired:
            self._proc.kill()
            self._proc.wait(timeout=5)
            raise RuntimeError(f"Process timed out on close: {self._cmd}")
        stderr_text = self._proc.stderr.read() if self._proc.stderr else ""
        return self._proc.returncode, stderr_text


def mcp_handshake(proc: JsonLineProcess) -> None:
    init_resp = proc.request(
        {
            "jsonrpc": "2.0",
            "id": 1,
            "method": "initialize",
            "params": {
                "protocolVersion": "2025-11-25",
                "capabilities": {},
                "clientInfo": {"name": "test_cli_integration", "version": "1.0"},
            },
        }
    )
    if "error" in init_resp:
        raise AssertionError(f"MCP initialize failed: {init_resp}")
    result = init_resp["result"]
    if result.get("protocolVersion") != "2025-11-25":
        raise AssertionError(f"Unexpected MCP protocolVersion: {result}")
    proc.send_only({"jsonrpc": "2.0", "method": "notifications/initialized"})


def parse_tool_payload(resp: dict[str, Any]) -> tuple[bool, dict[str, Any]]:
    if "error" in resp:
        raise AssertionError(f"Unexpected JSON-RPC error: {resp}")
    result = resp["result"]
    is_error = bool(result.get("isError", False))
    if not is_error and isinstance(result.get("structuredContent"), dict):
        return False, result["structuredContent"]
    content = result.get("content", [])
    if not content or not isinstance(content[0], dict) or "text" not in content[0]:
        raise AssertionError(f"Malformed MCP tool result: {resp}")
    return is_error, json.loads(content[0]["text"])


def test_astro_surface_device_flow(surface_bin: Path, dev: dict[str, Any]) -> None:
    device_id = dev["id"]
    control_id = dev["control_id"]
    encoding = dev["encoding"]
    value = dev["value"]

    # 1. Default simulation mode (read-only): initialize -> tools/list -> describe -> refuse set_input
    proc = JsonLineProcess([str(surface_bin), "--device", device_id, "--origin", "simulation"])
    try:
        mcp_handshake(proc)

        tools_resp = proc.request({"jsonrpc": "2.0", "id": 2, "method": "tools/list", "params": {}})
        tool_names = {t["name"] for t in tools_resp["result"]["tools"]}
        for required in (
            "surface_control_describe",
            "surface_control_state",
            "surface_control_set_input",
        ):
            if required not in tool_names:
                raise AssertionError(f"[{device_id}] Missing MCP tool '{required}' in {tool_names}")

        desc_resp = proc.request(
            {
                "jsonrpc": "2.0",
                "id": 3,
                "method": "tools/call",
                "params": {"name": "surface_control_describe", "arguments": {}},
            }
        )
        is_err, desc_payload = parse_tool_payload(desc_resp)
        if is_err:
            raise AssertionError(f"[{device_id}] surface_control_describe failed: {desc_payload}")
        expected = desc_payload["expected"]
        seq = desc_payload["latest_sequence"]

        # Read-only refusal on surface_control_set_input
        refusal_resp = proc.request(
            {
                "jsonrpc": "2.0",
                "id": 4,
                "method": "tools/call",
                "params": {
                    "name": "surface_control_set_input",
                    "arguments": {
                        "expected": expected,
                        "expected_sequence": seq,
                        "control_id": control_id,
                        "encoding": encoding,
                        "value": value,
                    },
                },
            }
        )
        is_err, refusal_payload = parse_tool_payload(refusal_resp)
        if not is_err or refusal_payload.get("code") != "permission_denied":
            raise AssertionError(
                f"[{device_id}] Expected read-only permission_denied, got is_err={is_err} payload={refusal_payload}"
            )
    finally:
        rc, stderr_text = proc.close()
        if rc != 0:
            raise AssertionError(f"[{device_id}] read-only astro-surface exited {rc}: {stderr_text}")

    # 2. Write-enabled simulation mode: set_input succeeds and state reflects update
    proc = JsonLineProcess(
        [str(surface_bin), "--device", device_id, "--origin", "simulation", "--write"]
    )
    try:
        mcp_handshake(proc)
        desc_resp = proc.request(
            {
                "jsonrpc": "2.0",
                "id": 2,
                "method": "tools/call",
                "params": {"name": "surface_control_describe", "arguments": {}},
            }
        )
        is_err, desc_payload = parse_tool_payload(desc_resp)
        if is_err:
            raise AssertionError(f"[{device_id}] write describe failed: {desc_payload}")

        set_resp = proc.request(
            {
                "jsonrpc": "2.0",
                "id": 3,
                "method": "tools/call",
                "params": {
                    "name": "surface_control_set_input",
                    "arguments": {
                        "expected": desc_payload["expected"],
                        "expected_sequence": desc_payload["latest_sequence"],
                        "control_id": control_id,
                        "encoding": encoding,
                        "value": value,
                    },
                },
            }
        )
        is_err, set_payload = parse_tool_payload(set_resp)
        if is_err or set_payload.get("control_id") != control_id:
            raise AssertionError(f"[{device_id}] set_input failed: is_err={is_err} {set_payload}")

        state_resp = proc.request(
            {
                "jsonrpc": "2.0",
                "id": 4,
                "method": "tools/call",
                "params": {
                    "name": "surface_control_state",
                    "arguments": {"instance_id": desc_payload["expected"]["instance_id"]},
                },
            }
        )
        is_err, state_payload = parse_tool_payload(state_resp)
        if is_err:
            raise AssertionError(f"[{device_id}] state failed: {state_payload}")
        inputs_map = state_payload.get("inputs", {})
        if control_id not in inputs_map:
            raise AssertionError(f"[{device_id}] control '{control_id}' missing from state inputs: {state_payload}")
        recorded_val = inputs_map[control_id]
        if recorded_val != value:
            raise AssertionError(
                f"[{device_id}] expected state.inputs[{control_id}] == {value}, got {recorded_val}"
            )
    finally:
        rc, stderr_text = proc.close()
        if rc != 0:
            raise AssertionError(f"[{device_id}] write astro-surface exited {rc}: {stderr_text}")

    # 3. Hardware origin (D35): unconditionally refuses set_input with permission_denied even when --write is passed!
    proc = JsonLineProcess(
        [str(surface_bin), "--device", device_id, "--origin", "hardware", "--write"]
    )
    try:
        mcp_handshake(proc)
        desc_resp = proc.request(
            {
                "jsonrpc": "2.0",
                "id": 2,
                "method": "tools/call",
                "params": {"name": "surface_control_describe", "arguments": {}},
            }
        )
        is_err, desc_payload = parse_tool_payload(desc_resp)
        if is_err:
            raise AssertionError(f"[{device_id}] hardware describe failed: {desc_payload}")
        if "hardware" not in desc_payload["profile"]["capabilities"]:
            raise AssertionError(f"[{device_id}] hardware capability missing: {desc_payload}")

        deny_resp = proc.request(
            {
                "jsonrpc": "2.0",
                "id": 3,
                "method": "tools/call",
                "params": {
                    "name": "surface_control_set_input",
                    "arguments": {
                        "expected": desc_payload["expected"],
                        "expected_sequence": desc_payload["latest_sequence"],
                        "control_id": control_id,
                        "encoding": encoding,
                        "value": value,
                    },
                },
            }
        )
        is_err, deny_payload = parse_tool_payload(deny_resp)
        if not is_err or deny_payload.get("code") != "permission_denied":
            raise AssertionError(
                f"[{device_id}] D35 VIOLATION: hardware origin did not return permission_denied: "
                f"is_err={is_err} payload={deny_payload}"
            )
    finally:
        rc, stderr_text = proc.close()
        if rc != 0:
            raise AssertionError(f"[{device_id}] hardware astro-surface exited {rc}: {stderr_text}")


def test_astro_surface_business_plugins(surface_bin: Path) -> None:
    proc = JsonLineProcess(
        [
            str(surface_bin),
            "--device",
            "faderport",
            "--origin",
            "simulation",
            "--write",
            "--agent-sim",
            "--robot-sim",
            "--chassis-sim",
            "--output-sim",
        ]
    )
    try:
        mcp_handshake(proc)

        tools_resp = proc.request({"jsonrpc": "2.0", "id": 2, "method": "tools/list", "params": {}})
        tool_names = {t["name"] for t in tools_resp["result"]["tools"]}
        expected_plugin_tools = [
            "surface_capabilities",
            "surface_agent_snapshot",
            "surface_robot_snapshot",
            "surface_chassis_snapshot",
            "surface_output_snapshot",
            "surface_output_enable",
        ]
        for name in expected_plugin_tools:
            if name not in tool_names:
                raise AssertionError(f"Missing business plugin tool '{name}' in {sorted(tool_names)}")

        caps_resp = proc.request(
            {
                "jsonrpc": "2.0",
                "id": 3,
                "method": "tools/call",
                "params": {"name": "surface_capabilities", "arguments": {}},
            }
        )
        is_err, caps_payload = parse_tool_payload(caps_resp)
        if is_err or not isinstance(caps_payload.get("instances"), list):
            raise AssertionError(f"surface_capabilities failed: is_err={is_err} {caps_payload}")

        plugin_calls = [
            ("surface_agent_snapshot", {"instance_id": "agent.default"}),
            ("surface_robot_snapshot", {"instance_id": "robot.reference"}),
            ("surface_chassis_snapshot", {"instance_id": "chassis.reference"}),
            ("surface_output_snapshot", {"instance_id": "output.parameters"}),
        ]
        next_id = 4
        for tool_name, call_args in plugin_calls:
            resp = proc.request(
                {
                    "jsonrpc": "2.0",
                    "id": next_id,
                    "method": "tools/call",
                    "params": {"name": tool_name, "arguments": call_args},
                }
            )
            next_id += 1
            is_err, payload = parse_tool_payload(resp)
            if is_err:
                raise AssertionError(f"Business plugin tool '{tool_name}' returned error: {payload}")
            if not isinstance(payload, dict) or not payload:
                raise AssertionError(f"Business plugin tool '{tool_name}' returned empty payload")

        enable_resp = proc.request(
            {
                "jsonrpc": "2.0",
                "id": next_id,
                "method": "tools/call",
                "params": {
                    "name": "surface_output_enable",
                    "arguments": {"instance_id": "output.parameters"},
                },
            }
        )
        is_err, enable_payload = parse_tool_payload(enable_resp)
        if is_err or not enable_payload.get("requested_enabled"):
            raise AssertionError(f"surface_output_enable failed: is_err={is_err} {enable_payload}")
    finally:
        rc, stderr_text = proc.close()
        if rc != 0:
            raise AssertionError(f"plugin astro-surface exited {rc}: {stderr_text}")


def test_astro_monitor(monitor_bin: Path) -> None:
    for dev in DEVICES:
        device_id = dev["id"]
        control_id = dev["control_id"]
        value = dev["value"]

        # 1. show --device <id> --json
        show_res = subprocess.run(
            [str(monitor_bin), "show", "--device", device_id, "--json"],
            capture_output=True,
            text=True,
            encoding="utf-8",
            timeout=10,
            check=False,
        )
        if show_res.returncode != 0:
            raise AssertionError(
                f"astro-monitor show ({device_id}) failed rc={show_res.returncode}: {show_res.stderr}"
            )
        show_json = json.loads(show_res.stdout)
        if show_json.get("id") != device_id:
            raise AssertionError(f"astro-monitor show returned wrong id: {show_json.get('id')}")
        if "controlProfile" not in show_json or "stateSnapshot" not in show_json:
            raise AssertionError(f"astro-monitor show missing profiles/state: {show_json.keys()}")

        # 2. probe --device <id> --loopback --json (virtual only, never touches physical hardware)
        probe_res = subprocess.run(
            [str(monitor_bin), "probe", "--device", device_id, "--loopback", "--json"],
            capture_output=True,
            text=True,
            encoding="utf-8",
            timeout=10,
            check=False,
        )
        if probe_res.returncode != 0:
            raise AssertionError(
                f"astro-monitor probe --loopback ({device_id}) failed rc={probe_res.returncode}: "
                f"stdout={probe_res.stdout} stderr={probe_res.stderr}"
            )
        probe_json = json.loads(probe_res.stdout)
        if probe_json.get("deviceId") != device_id or probe_json.get("matchedCount", 0) < 2:
            raise AssertionError(f"Unexpected probe result for {device_id}: {probe_json}")
        for ep in probe_json.get("endpoints", []):
            if not ep.get("isVirtual") or ep.get("isHardware"):
                raise AssertionError(f"Loopback probe matched non-virtual endpoint: {ep}")

        # 3. interactive session --device <id> --loopback --write JSON round-trip
        proc = JsonLineProcess(
            [str(monitor_bin), "session", "--device", device_id, "--loopback", "--write"]
        )
        try:
            desc_resp = proc.request({"command": "describe"})
            if not desc_resp.get("ok") or desc_resp["result"].get("device_id") != device_id:
                raise AssertionError(f"session describe ({device_id}) failed: {desc_resp}")

            set_resp = proc.request(
                {
                    "command": "set_input",
                    "control_id": control_id,
                    "value": value,
                }
            )
            if not set_resp.get("ok"):
                raise AssertionError(f"session set_input ({device_id}) failed: {set_resp}")

            state_resp = proc.request({"command": "state"})
            if not state_resp.get("ok"):
                raise AssertionError(f"session state ({device_id}) failed: {state_resp}")
            if state_resp["result"]["inputs"].get(control_id) != value:
                raise AssertionError(f"session state mismatch ({device_id}): {state_resp}")

            quit_resp = proc.request({"command": "quit"})
            if not quit_resp.get("ok") or quit_resp.get("command") != "quit":
                raise AssertionError(f"session quit ({device_id}) failed: {quit_resp}")
        finally:
            rc, stderr_text = proc.close()
            if rc != 0:
                raise AssertionError(
                    f"astro-monitor session ({device_id}) exited {rc}: {stderr_text}"
                )

    # Verify hardware-origin session unconditionally refuses set_input (D35)
    proc = JsonLineProcess(
        [
            str(monitor_bin),
            "session",
            "--device",
            "faderport",
            "--origin",
            "hardware",
            "--loopback",
            "--write",
        ]
    )
    try:
        deny_resp = proc.request({"command": "set_input", "control_id": "fader", "value": 1000})
        if deny_resp.get("ok") or deny_resp.get("error") != "permission_denied":
            raise AssertionError(f"Hardware monitor session did not deny set_input: {deny_resp}")
        proc.request({"command": "quit"})
    finally:
        rc, stderr_text = proc.close()
        if rc != 0:
            raise AssertionError(f"hardware session exited {rc}: {stderr_text}")

    # Verify X-Touch One native MidiRel local JSON session (used by external mock workbench)
    proc = JsonLineProcess(
        [
            str(monitor_bin),
            "session",
            "--device",
            "xtouch-one",
            "--source",
            "simulation",
            "--mode",
            "MidiRel",
            "--channel",
            "1",
        ]
    )
    try:
        st = proc.request({"id": "1", "op": "status"})
        if not st.get("ok") or st["result"]["mode"] != "MidiRel" or not st["result"]["connected"]:
            raise AssertionError(f"xtouch-one native session status failed: {st}")
        disp = proc.request({"id": "2", "op": "display", "args": ["lcd", "MOCK", "LINK"]})
        if not disp.get("ok") or disp["result"]["target"] != "lcd":
            raise AssertionError(f"xtouch-one native session display failed: {disp}")
        act = proc.request({"id": "3", "op": "act", "args": ["button", "10", "true"]})
        if not act.get("ok"):
            raise AssertionError(f"xtouch-one native session act failed: {act}")
        ev = proc.request({"id": "4", "op": "events", "after": 0})
        details = [entry["detail"] for entry in ev["result"]["entries"]]
        if not any(d.startswith("lcd ") for d in details) or "button.10 press true" not in details:
            raise AssertionError(f"xtouch-one native session events mismatch: {details}")
        conf = proc.request({"id": "5", "op": "confirm-fader-released", "args": ["1"]})
        if not conf.get("ok"):
            raise AssertionError(f"xtouch-one native session confirm-fader-released failed: {conf}")
        rec = proc.request({"id": "6", "op": "recall", "args": ["64"]})
        if not rec.get("ok") or rec["result"]["state"] != "applied":
            raise AssertionError(f"xtouch-one native session recall failed: {rec}")
        q = proc.request({"id": "7", "op": "quit"})
        if not q.get("ok"):
            raise AssertionError(f"xtouch-one native session quit failed: {q}")
    finally:
        rc, stderr_text = proc.close()
        if rc != 0:
            raise AssertionError(f"xtouch-one native session exited {rc}: {stderr_text}")

    # Verify PreSonus FaderPort v2 native local JSON session (used by external mock workbench)
    proc = JsonLineProcess(
        [
            str(monitor_bin),
            "session",
            "--device",
            "faderport",
            "--source",
            "simulation",
            "--mode",
            "Native",
            "--channel",
            "1",
        ]
    )
    try:
        st = proc.request({"id": "1", "op": "status"})
        if (
            not st.get("ok")
            or st["result"]["mode"] != "Native"
            or st["result"]["faderMax"] != 16383
            or not st["result"]["connected"]
        ):
            raise AssertionError(f"faderport native session status failed: {st}")
        disp = proc.request({"id": "2", "op": "display", "args": ["rgb", "3", "0", "127", "64", "on"]})
        if not disp.get("ok") or disp["result"]["target"] != "led.3":
            raise AssertionError(f"faderport native session rgb display failed: {disp}")
        act = proc.request({"id": "3", "op": "act", "args": ["button", "94", "true"]})
        if not act.get("ok"):
            raise AssertionError(f"faderport native session act failed: {act}")
        enc = proc.request({"id": "4", "op": "act", "args": ["encoder", "-2"]})
        if not enc.get("ok"):
            raise AssertionError(f"faderport native session encoder act failed: {enc}")
        ev = proc.request({"id": "5", "op": "events", "after": 0})
        details = [entry["detail"] for entry in ev["result"]["entries"]]
        if (
            "led.3 accepted" not in details
            or "button.94 press true" not in details
            or "encoder.turn relative -2" not in details
        ):
            raise AssertionError(f"faderport native session events mismatch: {details}")
        conf = proc.request({"id": "6", "op": "confirm-fader-released", "args": ["1"]})
        if not conf.get("ok"):
            raise AssertionError(f"faderport native session confirm-fader-released failed: {conf}")
        rec = proc.request({"id": "7", "op": "recall", "args": ["8192"]})
        if not rec.get("ok") or rec["result"]["state"] != "applied":
            raise AssertionError(f"faderport native session recall failed: {rec}")
        q = proc.request({"id": "8", "op": "quit"})
        if not q.get("ok"):
            raise AssertionError(f"faderport native session quit failed: {q}")
    finally:
        rc, stderr_text = proc.close()
        if rc != 0:
            raise AssertionError(f"faderport native session exited {rc}: {stderr_text}")

    # Command|8 native JSON session (simulation mode): heartbeat, LCD, ring, touch-gated recall
    c8_proc = JsonLineProcess(
        [
            str(monitor_bin),
            "session",
            "--device",
            "command8",
            "--source",
            "simulation",
            "--mode",
            "Native",
            "--channel",
            "1",
        ]
    )
    try:
        st = c8_proc.request({"id": "1", "op": "status"})
        if (
            not st.get("ok")
            or st["result"]["device"] != "command8"
            or st["result"]["mode"] != "Native"
            or not st["result"]["connected"]
        ):
            raise AssertionError(f"command8 native session status failed: {st}")
        hb = c8_proc.request({"id": "2", "op": "heartbeat"})
        if not hb.get("ok") or hb["result"]["sent"] != "90 00 7F":
            raise AssertionError(f"command8 native session heartbeat failed: {hb}")
        disp = c8_proc.request({"id": "3", "op": "display", "args": ["lcd", "top", "1", "AstroC8"]})
        if not disp.get("ok") or disp["result"]["target"] != "lcd.top.1":
            raise AssertionError(f"command8 native session lcd display failed: {disp}")
        ring = c8_proc.request({"id": "4", "op": "display", "args": ["ring", "1", "50"]})
        if not ring.get("ok") or ring["result"]["target"] != "ring.1":
            raise AssertionError(f"command8 native session ring display failed: {ring}")
        act = c8_proc.request({"id": "5", "op": "act", "args": ["button", "transport.play", "down"]})
        if not act.get("ok"):
            raise AssertionError(f"command8 native session act failed: {act}")
        recorded = c8_proc.request({"id": "5a", "op": "events", "after": 0})["result"]
        key = recorded["events"][-1]
        if (
            key["controlId"] != "transport.play"
            or key["pressed"] is not True
            or key["isHardwareOrigin"] is not False
            or key["endpointId"] != ""
            or "inputEndpoint" in st["result"]
            or not 0 <= key["receivedAtSec"] <= recorded["serverTimeSec"]
        ):
            raise AssertionError("Command|8 simulated input provenance mismatch")
        conf = c8_proc.request({"id": "6", "op": "confirm-fader-released", "args": ["1"]})
        if not conf.get("ok"):
            raise AssertionError(f"command8 native session confirm-fader-released failed: {conf}")
        rec = c8_proc.request({"id": "7", "op": "recall", "args": ["1", "512"]})
        if not rec.get("ok") or rec["result"]["value"] != 512:
            raise AssertionError(f"command8 native session recall failed: {rec}")
        q = c8_proc.request({"id": "8", "op": "quit"})
        if not q.get("ok"):
            raise AssertionError(f"command8 native session quit failed: {q}")
    finally:
        rc, stderr_text = c8_proc.close()
        if rc != 0:
            raise AssertionError(f"command8 native session exited {rc}: {stderr_text}")


def test_astro_review(review_bin: Path) -> None:
    with tempfile.TemporaryDirectory(prefix="astro_review_test_") as tmp_dir:
        tmp_path = Path(tmp_dir)

        # 1. Clean capture (read-only input button press + safe LED output) -> exit 0
        clean_path = tmp_path / "clean_faderport.jsonl"
        clean_lines = [
            {
                "device": "faderport",
                "sessionId": "test-clean-session",
                "startedAtIso": "2026-12-10T00:00:00Z",
                "mode": "observe",
                "endpointNames": ["PreSonus FP2 Loopback"],
                "formatVersion": 1,
            },
            {
                "seq": 1,
                "timestampMs": 100,
                "direction": "in",
                "rawHex": "90 5E 7F",
                "summary": "button.94",
                "isMotorCommand": False,
            },
            {
                "seq": 2,
                "timestampMs": 150,
                "direction": "out",
                "rawHex": "90 5E 7F",
                "summary": "led.play.on",
                "isMotorCommand": False,
            },
        ]
        clean_path.write_text(
            "\n".join(json.dumps(row, separators=(",", ":")) for row in clean_lines) + "\n",
            encoding="utf-8",
        )

        clean_res = subprocess.run(
            [str(review_bin), str(clean_path), "--device", "faderport", "--require-complete", "--json"],
            capture_output=True,
            text=True,
            encoding="utf-8",
            timeout=10,
            check=False,
        )
        if clean_res.returncode != 0:
            raise AssertionError(
                f"astro-review rejected clean capture rc={clean_res.returncode}: "
                f"stdout={clean_res.stdout} stderr={clean_res.stderr}"
            )
        clean_report = json.loads(clean_res.stdout)
        if not clean_report.get("valid") or clean_report.get("unauthorizedMotorOutputDetected"):
            raise AssertionError(f"Unexpected clean review report: {clean_report}")

        # 2. Capture containing unauthorized outgoing motor Pitch Bend (E0 00 40) -> non-zero exit!
        motor_path = tmp_path / "unauthorized_motor.jsonl"
        motor_lines = [
            {
                "device": "faderport",
                "sessionId": "test-motor-session",
                "startedAtIso": "2026-12-10T00:00:00Z",
                "mode": "observe",
                "endpointNames": ["PreSonus FP2 Loopback"],
                "formatVersion": 1,
            },
            {
                "seq": 1,
                "timestampMs": 100,
                "direction": "in",
                "rawHex": "90 5E 7F",
                "summary": "button.94",
                "isMotorCommand": False,
            },
            {
                "seq": 2,
                "timestampMs": 200,
                "direction": "out",
                "rawHex": "E0 00 40",
                "summary": "unauthorized.motor",
                "isMotorCommand": True,
            },
        ]
        motor_path.write_text(
            "\n".join(json.dumps(row, separators=(",", ":")) for row in motor_lines) + "\n",
            encoding="utf-8",
        )

        motor_res = subprocess.run(
            [str(review_bin), str(motor_path), "--device", "faderport", "--json"],
            capture_output=True,
            text=True,
            encoding="utf-8",
            timeout=10,
            check=False,
        )
        if motor_res.returncode == 0:
            raise AssertionError(
                f"astro-review FAILED TO REJECT unauthorized motor capture! stdout={motor_res.stdout}"
            )
        motor_report = json.loads(motor_res.stdout)
        if motor_report.get("valid") or not motor_report.get("unauthorizedMotorOutputDetected"):
            raise AssertionError(f"Expected unauthorizedMotorOutputDetected=true, got: {motor_report}")

        # 3. Command|8 capture containing unauthorized outgoing motor CC (B0 00 40) -> non-zero exit!
        c8_motor_path = tmp_path / "unauthorized_c8_motor.jsonl"
        c8_motor_lines = [
            {
                "device": "command8",
                "sessionId": "test-c8-motor",
                "startedAtIso": "2026-12-15T00:00:00Z",
                "mode": "observe",
                "endpointNames": ["Command8 Port 1"],
                "formatVersion": 1,
            },
            {
                "seq": 1,
                "timestampMs": 100,
                "direction": "out",
                "rawHex": "B0 00 40",
                "summary": "unauthorized.c8.motor",
                "isMotorCommand": False,
            },
        ]
        c8_motor_path.write_text(
            "\n".join(json.dumps(row, separators=(",", ":")) for row in c8_motor_lines) + "\n",
            encoding="utf-8",
        )
        c8_res = subprocess.run(
            [str(review_bin), str(c8_motor_path), "--device", "command8", "--json"],
            capture_output=True,
            text=True,
            encoding="utf-8",
            timeout=10,
            check=False,
        )
        if c8_res.returncode == 0:
            raise AssertionError(f"astro-review FAILED TO REJECT Command8 motor CC! stdout={c8_res.stdout}")
        c8_report = json.loads(c8_res.stdout)
        if c8_report.get("valid") or not c8_report.get("unauthorizedMotorOutputDetected"):
            raise AssertionError(f"Expected Command8 unauthorizedMotorOutputDetected=true, got: {c8_report}")


def main() -> int:
    parser = argparse.ArgumentParser(description="AstroController CLI end-to-end integration tests")
    parser.add_argument(
        "--build-dir",
        type=Path,
        default=Path("build/qt"),
        help="Path to the CMake build directory (default: build/qt)",
    )
    parser.add_argument(
        "--configuration",
        type=str,
        default="Release",
        help="Build configuration for multi-config generators (default: Release)",
    )
    args = parser.parse_args()

    surface_bin = locate_binary(args.build_dir, args.configuration, "astro-surface")
    monitor_bin = locate_binary(args.build_dir, args.configuration, "astro-monitor")
    review_bin = locate_binary(args.build_dir, args.configuration, "astro-review")

    print(f"[CLI-IT] astro-surface: {surface_bin}")
    print(f"[CLI-IT] astro-monitor: {monitor_bin}")
    print(f"[CLI-IT] astro-review : {review_bin}")

    for dev in DEVICES:
        print(f"[CLI-IT] Testing astro-surface MCP flow for {dev['id']}...")
        test_astro_surface_device_flow(surface_bin, dev)

    print("[CLI-IT] Testing astro-surface business plugins (--agent/robot/chassis/output-sim)...")
    test_astro_surface_business_plugins(surface_bin)

    print("[CLI-IT] Testing astro-monitor (show, probe --loopback, session --loopback)...")
    test_astro_monitor(monitor_bin)

    print("[CLI-IT] Testing astro-review (clean pass + unauthorized motor rejection)...")
    test_astro_review(review_bin)

    print("[CLI-IT] ALL CLI INTEGRATION TESTS PASSED.")
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except Exception as exc:
        print(f"[CLI-IT] FAILURE: {exc}", file=sys.stderr)
        sys.exit(1)
