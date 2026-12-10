// swift-tools-version: 6.0
import PackageDescription

let package = Package(
    name: "ConsoleCapture",
    platforms: [.macOS(.v14)],
    products: [
        .library(name: "ConsoleCapture", targets: ["ConsoleCapture"]),
    ],
    targets: [
        .target(name: "ConsoleCapture"),
        .testTarget(name: "ConsoleCaptureTests", dependencies: ["ConsoleCapture"]),
    ],
    swiftLanguageModes: [.v6]
)
