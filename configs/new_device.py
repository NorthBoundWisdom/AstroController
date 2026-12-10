#!/usr/bin/env python3
"""Scaffold a new AstroController hardware device package wired to the shared layers."""

from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MANIFEST_PATH = ROOT / "configs" / "manifest.json"
ID_PATTERN = re.compile(r"^[a-z][a-z0-9-]*$")


def to_pascal(device_id: str) -> str:
    return "".join(part.capitalize() for part in device_id.split("-") if part)


def render_files(device_id: str, display_name: str, manufacturer: str, model: str) -> dict[str, str]:
    pascal = to_pascal(device_id)
    review_bin = f"{device_id}-review"
    surface_bin = f"{device_id}-surface"
    capture_format = f"{device_id}-capture"

    package_swift = f"""// swift-tools-version: 6.0
import PackageDescription

let contracts: [Target.Dependency] = ["SurfaceControlContracts", "SurfacePluginContracts"].map {{
    .product(name: $0, package: "SurfacePlugins")
}}
let kit: [Target.Dependency] = [
    "SurfaceDeviceContracts", "SurfaceBindingContext", "SurfaceConnectionState", "SurfaceFeedbackPlanning",
].map {{ .product(name: $0, package: "ControlSurfaceKit") }}

let package = Package(
    name: "{pascal}Dev",
    platforms: [.macOS(.v14)],
    products: [
        .library(name: "{pascal}Adapter", targets: ["{pascal}Adapter"]),
        .library(name: "{pascal}Capture", targets: ["{pascal}Capture"]),
        .library(name: "{pascal}Surface", targets: ["{pascal}Surface"]),
        .executable(name: "{review_bin}", targets: ["{review_bin}"]),
        .executable(name: "{surface_bin}", targets: ["{surface_bin}"]),
    ],
    dependencies: [
        .package(path: "../../packages/SurfacePlugins"),
        .package(path: "../../packages/ControlSurfaceKit"),
        .package(path: "../../packages/ConsoleCoreMIDI"),
        .package(path: "../../packages/ConsoleCapture"),
        .package(path: "../../packages/ConsoleAppKit"),
        .package(path: "../../packages/ConsoleSurfaceHost"),
    ],
    targets: [
        .target(
            name: "{pascal}Adapter",
            dependencies: [
                .product(name: "ConsoleWorkspace", package: "ConsoleAppKit"),
            ] + kit),
        .target(
            name: "{pascal}Capture",
            dependencies: ["{pascal}Adapter", .product(name: "ConsoleCapture", package: "ConsoleCapture")]),
        .target(
            name: "{pascal}Surface",
            dependencies: [
                "{pascal}Adapter",
                .product(name: "ConsoleWorkspace", package: "ConsoleAppKit"),
                .product(name: "ConsoleSurfaceHost", package: "ConsoleSurfaceHost"),
            ] + kit + contracts),
        .executableTarget(
            name: "{review_bin}",
            dependencies: [
                "{pascal}Capture",
                .product(name: "ConsoleSurfaceHost", package: "ConsoleSurfaceHost"),
            ]),
        .executableTarget(
            name: "{surface_bin}",
            dependencies: [
                "{pascal}Adapter", "{pascal}Surface",
                .product(name: "ConsoleCoreMIDI", package: "ConsoleCoreMIDI"),
                .product(name: "ConsoleWorkspace", package: "ConsoleAppKit"),
                .product(name: "ConsoleSurfaceHost", package: "ConsoleSurfaceHost"),
            ] + kit + contracts),
        .testTarget(
            name: "{pascal}AdapterTests",
            dependencies: [
                "{pascal}Adapter", "{pascal}Capture", "{pascal}Surface",
                .product(name: "ConsoleWorkspace", package: "ConsoleAppKit"),
            ] + kit + contracts),
    ],
    swiftLanguageModes: [.v6]
)
"""

    adapter_swift = f"""import ConsoleWorkspace
import SurfaceDeviceContracts

public enum {pascal}MIDIMode: String, CaseIterable, Sendable {{
    case standard = "Standard"
}}

public struct {pascal}MIDIProfile: Equatable, Sendable {{
    public let mode: {pascal}MIDIMode
    public let channel: UInt8

    public init(mode: {pascal}MIDIMode = .standard, channel: UInt8 = 1) throws {{
        guard (1...16).contains(channel) else {{ throw {pascal}MIDIError.invalidChannel }}
        self.mode = mode
        self.channel = channel
    }}

    public struct DecodedInput: Equatable, Sendable {{
        public let elementID: String
        public let kind: InputKind
        public let value: DeviceValue
    }}

    public func decode(_ message: [UInt8]) -> DecodedInput? {{
        guard message.count == 3 else {{ return nil }}
        let status = message[0] & 0xF0
        let msgChannel = (message[0] & 0x0F) + 1
        guard msgChannel == channel else {{ return nil }}
        if status == 0x90, message[1] == 0 {{
            let pressed = message[2] > 0
            return DecodedInput(
                elementID: "button.0",
                kind: pressed ? .press : .release,
                value: .flag(pressed))
        }}
        return nil
    }}
}}

public enum {pascal}MIDIError: Error, Equatable, Sendable {{
    case invalidChannel
}}

public struct {pascal}InputCoverage: Equatable, Sendable {{
    public let profile: {pascal}MIDIProfile
    public private(set) var seen: Set<String> = []
    public private(set) var otherChannels: Set<UInt8> = []
    public private(set) var unrecognized: [[UInt8]] = []
    public private(set) var unrecognizedCount = 0

    public init(profile: {pascal}MIDIProfile) {{ self.profile = profile }}

    public var required: [String] {{ ["button.0.press", "button.0.release"] }}
    public var missing: [String] {{ required.filter {{ !seen.contains($0) }} }}

    public mutating func beginGeneration() {{}}

    public mutating func record(_ message: [UInt8]) {{
        if let event = profile.decode(message) {{
            seen.insert("\\(event.elementID).\\(event.kind.rawValue)")
        }} else {{
            unrecognizedCount += 1
            if unrecognized.count < 32 {{ unrecognized.append(message) }}
        }}
    }}
}}

public enum {pascal}WorkspaceProfile {{
    public static let profile = ConsoleWorkspaceProfile(
        deviceName: "{display_name}",
        valueControls: [],
        triggerControls: ["button.0"],
        faderMaximum: 127,
        standardParameters: [],
        standardBindings: [:])
}}
"""

    capture_swift = f"""import ConsoleCapture
import {pascal}Adapter

extension {pascal}InputCoverage: ConsoleCaptureCoverage {{}}

public enum {pascal}CaptureSpec: ConsoleCaptureDeviceSpec {{
    public static let format = "{capture_format}"

    public static func makeProfile(mode: String, channel: UInt8) throws -> {pascal}MIDIProfile {{
        guard let parsed = {pascal}MIDIMode(rawValue: mode) else {{
            throw ConsoleCaptureError.invalidHeader("mode")
        }}
        do {{ return try {pascal}MIDIProfile(mode: parsed, channel: channel) }} catch {{
            throw ConsoleCaptureError.invalidHeader("channel")
        }}
    }}

    public static func makeCoverage(profile: {pascal}MIDIProfile) -> {pascal}InputCoverage {{
        {pascal}InputCoverage(profile: profile)
    }}

    public static func isMotorOutput(_ message: [UInt8]) -> Bool {{ false }}
}}
"""

    surface_swift = f"""import ConsoleSurfaceHost
import ConsoleWorkspace
import Foundation
import SurfaceControlContracts
import SurfaceDeviceContracts
import SurfaceFeedbackPlanning
import SurfacePluginContracts
import {pascal}Adapter

extension {pascal}MIDIProfile {{
    public var hardwareControlProfile: ControlProfile {{
        ControlProfile(
            id: "{device_id}.hardware",
            version: "1.4",
            controls: [
                ControlDescriptor(
                    id: "button.0", inputKind: .button, encoding: .boolean,
                    feedbackKinds: [.indicator], acceptsInput: false)
            ],
            capabilities: [
                "hardware", "controls.stable_ids", "controls.input_declared",
                "input.button", "feedback.indicator", "feedback.unsequenced",
                "input.independent_sequence", "events.writer_id",
            ])
    }}
}}

public struct {pascal}SurfaceSimulation: ConsoleSurfaceSimulationBackend, Sendable {{
    public private(set) var controls: SurfaceControlSession
    private let profile: {pascal}MIDIProfile
    private let configuration: ConsoleConfiguration
    private static let writer = "simulation.stdio"

    public init(
        instanceID: String, epoch: String, profile: {pascal}MIDIProfile,
        configuration: ConsoleConfiguration = ConsoleConfiguration(device: "{display_name}")
    ) throws {{
        self.profile = profile
        self.configuration = configuration
        let base = profile.hardwareControlProfile
        let descriptors = base.controls.map {{ descriptor in
            ControlDescriptor(
                id: descriptor.id, inputKind: descriptor.input_kind, encoding: descriptor.encoding,
                range: descriptor.range, feedbackRange: descriptor.feedback_range,
                feedbackKinds: descriptor.feedback_kinds, acceptsInput: true)
        }}
        let simProfile = ControlProfile(
            id: "{device_id}.simulation", version: "1.3", controls: descriptors,
            capabilities: base.capabilities.filter {{ $0 != "hardware" }} + ["simulation"])
        controls = try SurfaceControlSession(instanceID: instanceID, epoch: epoch, profile: simProfile)
        try controls.seedInputs(["button.0": .bool(false)], at: 0)
    }}

    public mutating func expireHolds(at time: Double) throws {{}}

    public mutating func input(_ input: ControlInput, at time: Double) throws -> ControlEvent {{
        _ = try controls.validateInput(input, at: time, writerID: Self.writer)
        let unchanged = controls.isUnchanged(input)
        return try controls.recordInput(
            input, disposition: unchanged ? .ignored : .accepted,
            mappedValue: nil, reason: unchanged ? "no_change" : nil,
            origin: .remote, at: time, writerID: Self.writer)
    }}

    public mutating func feedback(_ feedback: ControlFeedback, at time: Double) throws -> ControlEvent {{
        try controls.validateFeedback(feedback, at: time, writerID: Self.writer)
        return try controls.recordFeedback(feedback, origin: .remote, at: time, writerID: Self.writer)
    }}

    public mutating func renew(_ request: ControlRenew, at time: Double) throws -> ControlRenewResult {{
        try controls.renew(request, at: time)
    }}

    public mutating func reset(expected: ControlExpected, sequence: String, newEpoch: String) throws {{
        try controls.validateExpected(expected)
        try controls.validateSequence(sequence)
        guard newEpoch != expected.epoch else {{ throw ControlContractError("invalid_argument") }}
        self = try Self(
            instanceID: expected.instance_id, epoch: newEpoch, profile: profile, configuration: configuration)
    }}
}}

public struct {pascal}HardwareSurface: ConsoleHardwareSurfaceBackend, Sendable {{
    public typealias DisplaySend = [UInt8]
    public private(set) var controls: SurfaceControlSession
    private let profile: {pascal}MIDIProfile
    private let allowWrite: Bool
    private let hardwareWriterID: String
    private let remoteWriterID: String

    public init(
        instanceID: String, epoch: String, profile: {pascal}MIDIProfile,
        outputPolicyWrite: Bool, hardwareWriterID: String, remoteWriterID: String
    ) throws {{
        self.profile = profile
        self.allowWrite = outputPolicyWrite
        self.hardwareWriterID = hardwareWriterID
        self.remoteWriterID = remoteWriterID
        controls = try SurfaceControlSession(
            instanceID: instanceID, epoch: epoch, profile: profile.hardwareControlProfile)
        try controls.validateWriterID(hardwareWriterID)
        try controls.validateWriterID(remoteWriterID)
    }}

    public mutating func transition(
        epoch: String, inputID: String, outputID: String, deviceID: String, at time: Double
    ) throws {{
        try controls.transitionHardware(epoch: epoch, linkState: .connected, at: time)
    }}

    public mutating func disconnect(epoch: String, at time: Double) throws {{
        try controls.transitionHardware(epoch: epoch, linkState: .disconnected, at: time)
    }}

    @discardableResult
    public mutating func receive(_ message: [UInt8], at time: Double) throws -> ControlEvent? {{
        guard let event = profile.decode(message), case .flag(let flag) = event.value else {{ return nil }}
        let input = ControlHardwareInput(
            expected: controls.expected, controlID: event.elementID,
            encoding: ControlEncoding.boolean.rawValue, value: .bool(flag))
        return try controls.recordHardwareInput(input, disposition: .accepted, at: time, writerID: hardwareWriterID)
    }}

    public mutating func issueDisplay(_ update: ControlFeedback, allowed: Bool, at time: Double) throws -> [UInt8] {{
        try controls.validateFeedback(update, at: time, writerID: remoteWriterID)
        guard allowWrite, allowed else {{ throw ControlContractError("permission_denied") }}
        guard update.control_id == "button.0", let state = update.value.stringValue,
            let velocity: UInt8 = state == "on" ? 127 : (state == "off" ? 0 : nil)
        else {{ throw ControlContractError("unsupported_feedback") }}
        return [0x90 | (profile.channel - 1), 0, velocity]
    }}

    public func sendBytes(_ send: [UInt8]) -> [UInt8] {{ send }}
    public func preflight(_ send: [UInt8]) -> FeedbackPreflight {{ allowWrite ? .permitted : .rejected(.staleScope) }}

    @discardableResult
    public mutating func completeDisplay(
        _ send: [UInt8], for update: ControlFeedback, result: FeedbackAttemptResult, at time: Double
    ) throws -> ControlEvent {{
        guard case .accepted = result else {{ throw ControlContractError("invalid_transition") }}
        return try controls.recordFeedback(update, origin: .remote, at: time, writerID: remoteWriterID)
    }}
}}
"""

    review_main = f"""import ConsoleSurfaceHost
import Foundation
import {pascal}Capture

exit(ConsoleReviewCLI.run({pascal}CaptureSpec.self, programName: "{review_bin}"))
"""

    surface_main = f"""import ConsoleCoreMIDI
import ConsoleSurfaceHost
import ConsoleWorkspace
import Foundation
import SurfaceControlContracts
import {pascal}Adapter
import {pascal}Surface

private enum {pascal}SurfaceCLISpec: ConsoleSurfaceCLISpec {{
    static let programName = "{surface_bin}"
    static let deviceDisplayName = "{display_name}"
    static let usage =
        "usage: {surface_bin} [--mode Standard] [--channel 1-16] [--write [--admin]] [--agent-sim] [--robot-sim] [--chassis-sim] [--output-sim] [--hardware-input <id> [--hardware-output <id> --write]]"
    static let defaultMode = {pascal}MIDIMode.standard.rawValue
    static let deviceMatcher = MIDIDeviceMatcher(manufacturer: "{manufacturer}", models: ["{model}"])
    static var defaultConfiguration: ConsoleConfiguration {{ ConsoleConfiguration(device: "{display_name}") }}

    static func makeProfile(mode: String, channel: UInt8) throws -> {pascal}MIDIProfile {{
        guard let selected = {pascal}MIDIMode(rawValue: mode) else {{
            throw ControlContractError("invalid_argument")
        }}
        return try {pascal}MIDIProfile(mode: selected, channel: channel)
    }}

    static func decodeConfiguration(_ data: Data) throws -> ConsoleConfiguration {{
        try ConsoleConfiguration.decode(data, profile: {pascal}WorkspaceProfile.profile)
    }}

    static func makeSimulation(
        instanceID: String, epoch: String, profile: {pascal}MIDIProfile, configuration: ConsoleConfiguration
    ) throws -> {pascal}SurfaceSimulation {{
        try {pascal}SurfaceSimulation(
            instanceID: instanceID, epoch: epoch, profile: profile, configuration: configuration)
    }}

    static func makeHardware(
        instanceID: String, epoch: String, profile: {pascal}MIDIProfile, outputPolicyWrite: Bool,
        hardwareWriterID: String, remoteWriterID: String
    ) throws -> {pascal}HardwareSurface {{
        try {pascal}HardwareSurface(
            instanceID: instanceID, epoch: epoch, profile: profile,
            outputPolicyWrite: outputPolicyWrite,
            hardwareWriterID: hardwareWriterID, remoteWriterID: remoteWriterID)
    }}
}}

exit(ConsoleSurfaceCLI.run({pascal}SurfaceCLISpec.self))
"""

    tests_swift = f"""import Foundation
import SurfaceControlContracts
import Testing
import {pascal}Adapter
import {pascal}Surface

@Suite("{pascal}AdapterTests")
struct {pascal}AdapterTests {{
    @Test
    func decodesButtonAndRefusesRemoteHardwareInput() throws {{
        let profile = try {pascal}MIDIProfile(mode: .standard, channel: 1)
        let press = try #require(profile.decode([0x90, 0, 127]))
        #expect(press.elementID == "button.0")
        #expect(profile.hardwareControlProfile.controls.allSatisfy {{ $0.accepts_input == false }})

        var sim = try {pascal}SurfaceSimulation(instanceID: "sim.1", epoch: "e1", profile: profile)
        let event = try sim.input(
            ControlInput(
                expected: sim.controls.expected, expectedInputSequence: "0",
                controlID: "button.0", encoding: ControlEncoding.boolean.rawValue, value: .bool(true)),
            at: 1)
        #expect(event.disposition == .accepted)
    }}
}}
"""

    workflow_py = f"""#!/usr/bin/env python3
\"\"\"Build, test and run {display_name} through SwiftPM.\"\"\"

import argparse
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SCRATCH = ["--scratch-path", "build/swiftpm"]
PRODUCTS = ("{review_bin}", "{surface_bin}")


def swift(*arguments: str) -> int:
    return subprocess.run(["swift", *arguments], cwd=ROOT).returncode


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    actions = parser.add_subparsers(dest="action", required=True)
    build = actions.add_parser("build")
    build.add_argument("--configuration", choices=("debug", "release"), default="debug")
    actions.add_parser("test")
    run = actions.add_parser("run")
    run.add_argument("product", choices=PRODUCTS)
    run.add_argument("arguments", nargs=argparse.REMAINDER)
    args = parser.parse_args()

    if args.action == "build":
        return swift("build", *SCRATCH, "--configuration", args.configuration)
    if args.action == "test":
        return swift("test", *SCRATCH)
    return swift("run", *SCRATCH, args.product, *args.arguments)


if __name__ == "__main__":
    sys.exit(main())
"""

    freecm_json = (
        json.dumps(
            {
                "version": 2,
                "commands": {
                    "config": [
                        {
                            "id": "local-swift",
                            "label": "Local Swift",
                            "description": f"Validate the {display_name} Swift package",
                            "command": "swift",
                            "args": ["package", "describe"],
                            "default": True,
                            "defaults": {"build": "debug", "test": "unit"},
                        }
                    ],
                    "build": [
                        {
                            "id": "debug",
                            "label": "Debug",
                            "command": "python3",
                            "args": ["-B", "configs/workflow.py", "build"],
                            "configurations": ["local-swift"],
                        }
                    ],
                    "test": [
                        {
                            "id": "unit",
                            "label": "Swift Tests",
                            "command": "python3",
                            "args": ["-B", "configs/workflow.py", "test"],
                            "configurations": ["local-swift"],
                        }
                    ],
                },
            },
            indent=2,
        )
        + "\n"
    )

    readme = f"""# {display_name}

Device adapter package for **{display_name}**, scaffolded on top of the shared AstroController layers
(`ControlSurfaceKit`, `ConsoleCoreMIDI`, `ConsoleCapture`, `ConsoleAppKit`, `ConsoleSurfaceHost`).

## Checklist

1. Fill in protocol constants, input decoding, display encoding, and safety rules in `Sources/{pascal}Adapter/`.
2. Update `Sources/{pascal}Capture/{pascal}CaptureSpec.swift` with motor-output detection (if motorized).
3. Verify offline tests and boundaries:
   ```bash
   python3 -B configs/check_boundaries.py
   python3 -B configs/workflow.py check {device_id}
   ```
"""

    return {
        "Package.swift": package_swift,
        f"Sources/{pascal}Adapter/{pascal}Adapter.swift": adapter_swift,
        f"Sources/{pascal}Capture/{pascal}CaptureSpec.swift": capture_swift,
        f"Sources/{pascal}Surface/{pascal}Surface.swift": surface_swift,
        f"Sources/{review_bin}/main.swift": review_main,
        f"Sources/{surface_bin}/main.swift": surface_main,
        f"Tests/{pascal}AdapterTests/{pascal}AdapterTests.swift": tests_swift,
        "configs/workflow.py": workflow_py,
        "configs/freecm.commands.jsonc": freecm_json,
        "README.md": readme,
    }


def register_in_manifest(device_id: str, display_name: str) -> None:
    manifest = json.loads(MANIFEST_PATH.read_text(encoding="utf-8"))
    if any(entry["id"] == device_id for entry in manifest.get("devices", [])):
        raise SystemExit(f"Device '{device_id}' is already registered in configs/manifest.json")
    manifest["devices"].append(
        {
            "id": device_id,
            "name": display_name,
            "path": f"devices/{device_id}",
            "platforms": ["macos", "linux"],
            "depends_on": [
                "surface-plugins",
                "control-surface-kit",
                "console-coremidi",
                "console-capture",
                "console-appkit",
                "console-surface-host",
            ],
            "extra_checks": [],
        }
    )
    MANIFEST_PATH.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("device_id", help="Lowercase kebab-case device id (e.g. nano-kontrol)")
    parser.add_argument("--name", required=True, help="Human-readable device display name")
    parser.add_argument("--manufacturer", help="MIDI manufacturer matcher (defaults to first word of --name)")
    parser.add_argument("--model", help="MIDI model matcher (defaults to --name)")
    parser.add_argument("--register", action="store_true", help="Also register the new device in configs/manifest.json")
    parser.add_argument("--dry-run", action="store_true", help="Print files to be created without writing")
    args = parser.parse_args()

    if not ID_PATTERN.match(args.device_id):
        print(f"Invalid device_id '{args.device_id}': must match {ID_PATTERN.pattern}", file=sys.stderr)
        return 2

    target_dir = ROOT / "devices" / args.device_id
    if target_dir.exists():
        print(f"Refusing to overwrite existing directory: {target_dir}", file=sys.stderr)
        return 2

    manufacturer = args.manufacturer or args.name.split()[0]
    model = args.model or args.name
    files = render_files(args.device_id, args.name, manufacturer, model)

    if args.dry_run:
        for rel in sorted(files):
            print(f"devices/{args.device_id}/{rel}")
        if args.register:
            print("configs/manifest.json (would append device entry)")
        return 0

    for rel, content in files.items():
        path = target_dir / rel
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(content, encoding="utf-8")
        if rel.endswith(".py"):
            path.chmod(0o755)

    if args.register:
        register_in_manifest(args.device_id, args.name)

    print(f"Scaffolded devices/{args.device_id} ({len(files)} files).")
    return 0


if __name__ == "__main__":
    sys.exit(main())
