import ConsoleSurfaceHost
import Foundation
import XTouchOneCapture

// Reads one capture file and prints its review. It opens no MIDI endpoint.
exit(ConsoleReviewCLI.run(XTouchOneCaptureSpec.self, programName: "xtouch-one-review"))
