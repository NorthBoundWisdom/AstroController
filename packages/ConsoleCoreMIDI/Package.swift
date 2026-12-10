// swift-tools-version: 6.0
import PackageDescription

let package = Package(
    name: "ConsoleCoreMIDI",
    platforms: [.macOS(.v14)],
    products: [
        .library(name: "ConsoleCoreMIDI", targets: ["ConsoleCoreMIDI"]),
    ],
    targets: [
        .target(
            name: "ConsoleCoreMIDI",
            linkerSettings: [.linkedFramework("CoreMIDI", .when(platforms: [.macOS]))]
        ),
        .testTarget(
            name: "ConsoleCoreMIDITests",
            dependencies: ["ConsoleCoreMIDI"]
        ),
    ],
    swiftLanguageModes: [.v6]
)
