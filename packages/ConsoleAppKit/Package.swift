// swift-tools-version: 6.0
import PackageDescription

let package = Package(
    name: "ConsoleAppKit",
    platforms: [.macOS(.v14)],
    products: [
        .library(name: "ConsoleWorkspace", targets: ["ConsoleWorkspace"]),
        .library(name: "ConsoleAppKit", targets: ["ConsoleAppKit"]),
    ],
    dependencies: [
        .package(path: "../SurfacePlugins"),
        .package(path: "../ControlSurfaceKit"),
        .package(path: "../ConsoleCoreMIDI"),
        .package(path: "../ConsoleCapture"),
    ],
    targets: [
        .target(
            name: "ConsoleWorkspace",
            dependencies: [
                .product(name: "SurfacePluginContracts", package: "SurfacePlugins"),
                .product(name: "SurfaceDeviceContracts", package: "ControlSurfaceKit"),
            ]
        ),
        .target(
            name: "ConsoleAppKit",
            dependencies: [
                "ConsoleWorkspace",
                .product(name: "ConsoleCoreMIDI", package: "ConsoleCoreMIDI"),
                .product(name: "ConsoleCapture", package: "ConsoleCapture"),
                .product(name: "SurfacePluginContracts", package: "SurfacePlugins"),
                .product(name: "AgentPlugin", package: "SurfacePlugins"),
                .product(name: "ExampleParameterSets", package: "SurfacePlugins"),
                .product(name: "RobotPlugin", package: "SurfacePlugins"),
            ]
        ),
        .testTarget(
            name: "ConsoleWorkspaceTests",
            dependencies: [
                "ConsoleWorkspace",
                .product(name: "SurfacePluginContracts", package: "SurfacePlugins"),
                .product(name: "SurfaceDeviceContracts", package: "ControlSurfaceKit"),
            ]
        ),
    ],
    swiftLanguageModes: [.v6]
)
