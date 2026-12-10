# ConsoleCoreMIDI

Shared cross-platform MIDI 1.0 UMP packet codec, device matcher, auto-connection selector, and macOS CoreMIDI I/O layer for AstroController devices.

- **Platforms**: macOS 14+ & Linux (Swift 6). Pure value types (`MIDIUniversalPackets`, `MIDIDeviceMatcher`, `MIDIAutoConnection`) build and test on both macOS and Linux; CoreMIDI endpoint/input/output wrappers compile under `#if canImport(CoreMIDI)`.
- **Safety**: Endpoints are matched explicitly by manufacturer/model/physicality; loopback tests (`CONSOLE_COREMIDI_TESTS=1`) use only test-owned virtual endpoints and never open or send to physical MIDI devices.
- **Checks**:
  ```bash
  python3 -B configs/workflow.py check console-coremidi
  # Optional macOS virtual-endpoint loopback test (no physical hardware touched):
  CONSOLE_COREMIDI_TESTS=1 swift test --package-path packages/ConsoleCoreMIDI --scratch-path packages/ConsoleCoreMIDI/build/swiftpm
  ```
