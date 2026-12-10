# ConsoleCapture

Shared cross-platform MIDI byte-stream framer, JSONL capture codec, offline coverage/integrity reviewer, and motor-output auditor for AstroController devices.

- **Platforms**: macOS 14+ & Linux (Swift 6, Foundation only).
- **Usage**: Each device defines a thin `ConsoleCaptureDeviceSpec` (format identifier, profile parser, input coverage tracker, and motor-output predicate) and gets full capture parsing, serialization, review reporting, and foreign-capture inspection automatically.
- **Checks**:
  ```bash
  python3 -B configs/workflow.py check console-capture
  ```
