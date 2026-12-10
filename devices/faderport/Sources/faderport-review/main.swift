import ConsoleSurfaceHost
import FaderPortCapture
import Foundation

// Reads one capture file and prints its review. It opens no MIDI endpoint.
exit(ConsoleReviewCLI.run(FaderPortCaptureSpec.self, programName: "faderport-review"))
