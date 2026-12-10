// swift-tools-version: 6.0
import PackageDescription

let package = Package(
    name: "ConsoleSurfaceHost",
    platforms: [.macOS(.v14)],
    products: [
        .library(name: "ConsoleSurfaceHost", targets: ["ConsoleSurfaceHost"]),
    ],
    dependencies: [
        .package(path: "../SurfacePlugins"),
        .package(path: "../ControlSurfaceKit"),
        .package(path: "../ConsoleCoreMIDI"),
        .package(path: "../ConsoleCapture"),
        .package(path: "../ConsoleAppKit"),
    ],
    targets: [
        .target(
            name: "ConsoleSurfaceHost",
            dependencies: [
                .product(name: "SurfaceControlContracts", package: "SurfacePlugins"),
                .product(name: "SurfacePluginContracts", package: "SurfacePlugins"),
                .product(name: "RemoteToolContracts", package: "SurfacePlugins"),
                .product(name: "AgentPlugin", package: "SurfacePlugins"),
                .product(name: "AgentRemoteBinding", package: "SurfacePlugins"),
                .product(name: "RobotPlugin", package: "SurfacePlugins"),
                .product(name: "RobotRemoteBinding", package: "SurfacePlugins"),
                .product(name: "ChassisPlugin", package: "SurfacePlugins"),
                .product(name: "ChassisRemoteBinding", package: "SurfacePlugins"),
                .product(name: "ParameterOutputPlugin", package: "SurfacePlugins"),
                .product(name: "OutputRemoteBinding", package: "SurfacePlugins"),
                .product(name: "SurfaceDeviceContracts", package: "ControlSurfaceKit"),
                .product(name: "SurfaceFeedbackPlanning", package: "ControlSurfaceKit"),
                .product(name: "ConsoleCoreMIDI", package: "ConsoleCoreMIDI"),
                .product(name: "ConsoleCapture", package: "ConsoleCapture"),
                .product(name: "ConsoleWorkspace", package: "ConsoleAppKit"),
            ]
        ),
        .testTarget(
            name: "ConsoleSurfaceHostTests",
            dependencies: [
                "ConsoleSurfaceHost",
                .product(name: "SurfaceControlContracts", package: "SurfacePlugins"),
                .product(name: "SurfacePluginContracts", package: "SurfacePlugins"),
                .product(name: "SurfaceDeviceContracts", package: "ControlSurfaceKit"),
                .product(name: "SurfaceFeedbackPlanning", package: "ControlSurfaceKit"),
                .product(name: "ConsoleCapture", package: "ConsoleCapture"),
                .product(name: "ConsoleWorkspace", package: "ConsoleAppKit"),
            ]
        ),
    ],
    swiftLanguageModes: [.v6]
)
