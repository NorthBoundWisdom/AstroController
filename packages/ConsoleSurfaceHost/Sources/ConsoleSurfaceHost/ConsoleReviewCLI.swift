import ConsoleCapture
import Foundation

/// Shared offline capture-review CLI entry point. Opens no MIDI endpoints.
public enum ConsoleReviewCLI {
    public struct Evaluation: Equatable, Sendable {
        public let stdout: String
        public let stderr: String
        public let exitCode: Int32
    }

    public static func evaluate<Spec: ConsoleCaptureDeviceSpec>(
        _: Spec.Type,
        programName: String,
        arguments: [String]
    ) -> Evaluation {
        let requireComplete = arguments.contains("--require-complete")
        let paths = arguments.filter { !$0.hasPrefix("--") }
        guard paths.count == 1, arguments.allSatisfy({ !$0.hasPrefix("--") || $0 == "--require-complete" }) else {
            return Evaluation(
                stdout: "",
                stderr: "usage: \(programName) [--require-complete] <capture.jsonl>\n",
                exitCode: 2
            )
        }
        do {
            let file = try FileHandle(forReadingFrom: URL(fileURLWithPath: paths[0]))
            let data = try file.read(upToCount: ConsoleCapture<Spec>.maximumBytes + 1) ?? Data()
            try file.close()
            guard data.count <= ConsoleCapture<Spec>.maximumBytes else { throw ConsoleCaptureError.tooLarge }
            let review = try ConsoleCaptureInspection<Spec>(jsonLines: String(decoding: data, as: UTF8.self))
            let exitCode: Int32
            if !requireComplete {
                exitCode = 0
            } else if case .native(_, let native) = review, native.isComplete {
                exitCode = 0
            } else {
                exitCode = 1
            }
            return Evaluation(stdout: review.text, stderr: "", exitCode: exitCode)
        } catch {
            return Evaluation(stdout: "", stderr: "\(programName): \(error)\n", exitCode: 2)
        }
    }

    public static func run<Spec: ConsoleCaptureDeviceSpec>(
        _ spec: Spec.Type,
        programName: String,
        arguments: [String] = Array(CommandLine.arguments.dropFirst())
    ) -> Int32 {
        let result = evaluate(spec, programName: programName, arguments: arguments)
        if !result.stdout.isEmpty {
            print(result.stdout, terminator: "")
        }
        if !result.stderr.isEmpty {
            FileHandle.standardError.write(Data(result.stderr.utf8))
        }
        return result.exitCode
    }
}
