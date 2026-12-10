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
    name: "XTouchOneDev",
    platforms: [.macOS(.v14)],
    products: [
        .library(name: "XTouchOneAdapter", targets: ["XTouchOneAdapter"]),
        // Offline stand-in for the device. The adapter, surface and transport never depend on it;
        // the app uses it for its mock link and to draw what was sent.
        .library(name: "XTouchOneSurface", targets: ["XTouchOneSurface"]),
        .library(name: "XTouchOneCapture", targets: ["XTouchOneCapture"]),
        .executable(name: "xtouch-one-review", targets: ["xtouch-one-review"]),
        .executable(name: "xtouch-one-monitor", targets: ["xtouch-one-monitor"]),
        .executable(name: "xtouch-one-surface", targets: ["xtouch-one-surface"]),
        // The panel app. Its sources compile to a stub outside macOS.
        .executable(name: "XTouchOneApp", targets: ["XTouchOneApp"]),
        .library(name: "XTouchOnePanel", targets: ["XTouchOnePanel"]),
        .library(name: "XTouchOneSimulator", targets: ["XTouchOneSimulator"]),
    ],
    dependencies: [
        .package(path: "../../packages/ControlSurfaceKit"),
        .package(path: "../../packages/SurfacePlugins"),
        .package(path: "../../packages/ConsoleCoreMIDI"),
        .package(path: "../../packages/ConsoleCapture"),
        .package(path: "../../packages/ConsoleAppKit"),
    ],
    targets: [
        .target(name: "XTouchOneAdapter", dependencies: kit),
        .testTarget(name: "XTouchOneAdapterTests", dependencies: ["XTouchOneAdapter"] + kit),
        .target(name: "XTouchOneSimulator", dependencies: ["XTouchOneAdapter"]),
        .target(
            name: "XTouchOneCapture",
            dependencies: ["XTouchOneAdapter", .product(name: "ConsoleCapture", package: "ConsoleCapture")]),
        .target(
            name: "XTouchOneSurface",
            dependencies: ["XTouchOneAdapter", "XTouchOnePanel", "XTouchOneCapture"] + kit + contracts),
        .testTarget(
            name: "XTouchOneSurfaceTests",
            dependencies: ["XTouchOneAdapter", "XTouchOneSurface", "XTouchOneSimulator"] + kit + contracts),
        .target(
            name: "XTouchOnePanel",
            dependencies: [
                "XTouchOneAdapter", "XTouchOneSimulator", "XTouchOneCapture",
                .product(name: "ConsoleWorkspace", package: "ConsoleAppKit"),
                .product(name: "AgentPlugin", package: "SurfacePlugins"),
            ] + kit + contracts),
        .testTarget(
            name: "XTouchOnePanelTests",
            dependencies: [
                "XTouchOneAdapter", "XTouchOnePanel", "XTouchOneCapture",
                .product(name: "ConsoleWorkspace", package: "ConsoleAppKit"),
            ] + kit + contracts),
        .executableTarget(
            name: "XTouchOneApp",
            dependencies: [
                "XTouchOneAdapter", "XTouchOnePanel", "XTouchOneSimulator", "XTouchOneCapture",
                .product(name: "ConsoleCoreMIDI", package: "ConsoleCoreMIDI"),
                .product(name: "ConsoleCapture", package: "ConsoleCapture"),
                .product(name: "ConsoleWorkspace", package: "ConsoleAppKit"),
                .product(name: "ConsoleAppKit", package: "ConsoleAppKit"),
                .product(name: "AgentPlugin", package: "SurfacePlugins"),
            ] + kit + contracts),
        .executableTarget(
            name: "xtouch-one-monitor",
            dependencies: [
                "XTouchOneAdapter", "XTouchOneCapture", "XTouchOnePanel",
                .product(name: "ConsoleCoreMIDI", package: "ConsoleCoreMIDI"),
                .product(name: "ConsoleCapture", package: "ConsoleCapture"),
            ] + kit),
        .executableTarget(name: "xtouch-one-review", dependencies: ["XTouchOneCapture"]),
        .executableTarget(
            name: "xtouch-one-surface",
            dependencies: [
                "XTouchOneAdapter", "XTouchOneSurface", "XTouchOnePanel",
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
            name: "XTouchOneCaptureTests", dependencies: ["XTouchOneAdapter", "XTouchOneCapture", "XTouchOneSimulator"]),
        .testTarget(name: "XTouchOneSimulatorTests", dependencies: ["XTouchOneAdapter", "XTouchOneSimulator"] + kit),
    ],
    swiftLanguageModes: [.v6]
)
