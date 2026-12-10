// swift-tools-version: 6.0
import Foundation
import PackageDescription

// In the monorepo, shared libraries live in-tree under packages/.

let contracts: [Target.Dependency] = ["SurfaceControlContracts", "SurfacePluginContracts"].map {
    .product(name: $0, package: "SurfacePlugins")
}
let kit: [Target.Dependency] = [
    "SurfaceDeviceContracts", "SurfaceBindingContext", "SurfaceConnectionState", "SurfaceFeedbackPlanning",
].map { .product(name: $0, package: "ControlSurfaceKit") }

let package = Package(
    name: "FaderPortDev",
    platforms: [.macOS(.v14)],
    products: [
        .library(name: "FaderPortAdapter", targets: ["FaderPortAdapter"]),
        // Offline stand-in for the device. The adapter, surface and transport never depend on it;
        // the app uses it for its mock link and to draw what was sent.
        .library(name: "FaderPortSurface", targets: ["FaderPortSurface"]),
        .library(name: "FaderPortCapture", targets: ["FaderPortCapture"]),
        .executable(name: "faderport-review", targets: ["faderport-review"]),
        .executable(name: "faderport-monitor", targets: ["faderport-monitor"]),
        .executable(name: "faderport-surface", targets: ["faderport-surface"]),
        // The panel app. Its sources compile to a stub outside macOS.
        .executable(name: "FaderPortApp", targets: ["FaderPortApp"]),
        .library(name: "FaderPortPanel", targets: ["FaderPortPanel"]),
        .library(name: "FaderPortSimulator", targets: ["FaderPortSimulator"]),
    ],
    dependencies: [
        .package(path: "../../packages/ControlSurfaceKit"),
        .package(path: "../../packages/SurfacePlugins"),
        .package(path: "../../packages/ConsoleCoreMIDI"),
        .package(path: "../../packages/ConsoleCapture"),
        .package(path: "../../packages/ConsoleAppKit"),
    ],
    targets: [
        .target(name: "FaderPortAdapter", dependencies: kit),
        .testTarget(name: "FaderPortAdapterTests", dependencies: ["FaderPortAdapter"] + kit),
        .target(name: "FaderPortSimulator", dependencies: ["FaderPortAdapter"]),
        .target(
            name: "FaderPortCapture",
            dependencies: ["FaderPortAdapter", .product(name: "ConsoleCapture", package: "ConsoleCapture")]),
        .target(
            name: "FaderPortSurface",
            dependencies: ["FaderPortAdapter", "FaderPortPanel", "FaderPortCapture"] + kit + contracts),
        .testTarget(
            name: "FaderPortSurfaceTests",
            dependencies: ["FaderPortAdapter", "FaderPortSurface", "FaderPortSimulator"] + kit + contracts),
        .target(
            name: "FaderPortPanel",
            dependencies: [
                "FaderPortAdapter", "FaderPortSimulator", "FaderPortCapture",
                .product(name: "ConsoleWorkspace", package: "ConsoleAppKit"),
                .product(name: "AgentPlugin", package: "SurfacePlugins"),
            ] + kit + contracts),
        .testTarget(
            name: "FaderPortPanelTests",
            dependencies: [
                "FaderPortAdapter", "FaderPortPanel", "FaderPortCapture",
                .product(name: "ConsoleWorkspace", package: "ConsoleAppKit"),
            ] + kit + contracts),
        .executableTarget(
            name: "FaderPortApp",
            dependencies: [
                "FaderPortAdapter", "FaderPortPanel", "FaderPortSimulator", "FaderPortCapture",
                .product(name: "ConsoleCoreMIDI", package: "ConsoleCoreMIDI"),
                .product(name: "ConsoleCapture", package: "ConsoleCapture"),
                .product(name: "ConsoleWorkspace", package: "ConsoleAppKit"),
                .product(name: "ConsoleAppKit", package: "ConsoleAppKit"),
                .product(name: "AgentPlugin", package: "SurfacePlugins"),
            ] + kit + contracts),
        .executableTarget(
            name: "faderport-monitor",
            dependencies: [
                "FaderPortAdapter", "FaderPortCapture", "FaderPortPanel",
                .product(name: "ConsoleCoreMIDI", package: "ConsoleCoreMIDI"),
                .product(name: "ConsoleCapture", package: "ConsoleCapture"),
            ] + kit),
        .executableTarget(name: "faderport-review", dependencies: ["FaderPortCapture"]),
        .executableTarget(
            name: "faderport-surface",
            dependencies: [
                "FaderPortAdapter", "FaderPortSurface", "FaderPortPanel",
                .product(name: "ConsoleCoreMIDI", package: "ConsoleCoreMIDI"),
                .product(name: "RemoteToolContracts", package: "SurfacePlugins"),
                .product(name: "AgentPlugin", package: "SurfacePlugins"),
                .product(name: "AgentRemoteBinding", package: "SurfacePlugins"),
                .product(name: "RobotPlugin", package: "SurfacePlugins"),
                .product(name: "RobotRemoteBinding", package: "SurfacePlugins"),
                .product(name: "ChassisPlugin", package: "SurfacePlugins"),
                .product(name: "ChassisRemoteBinding", package: "SurfacePlugins"),
                .product(name: "ParameterOutputPlugin", package: "SurfacePlugins"),
                .product(name: "OutputRemoteBinding", package: "SurfacePlugins"),
            ] + contracts),
        .testTarget(
            name: "FaderPortCaptureTests", dependencies: ["FaderPortAdapter", "FaderPortCapture", "FaderPortSimulator"]),
        .testTarget(name: "FaderPortSimulatorTests", dependencies: ["FaderPortAdapter", "FaderPortSimulator"] + kit),
    ],
    swiftLanguageModes: [.v6]
)
