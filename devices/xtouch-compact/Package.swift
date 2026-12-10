// swift-tools-version: 6.0
import Foundation
import PackageDescription

// In the monorepo, shared libraries live in-tree under packages/.
let surfacePlugins: Package.Dependency = .package(path: "../../packages/SurfacePlugins")
let controlSurfaceKit: Package.Dependency = .package(path: "../../packages/ControlSurfaceKit")
let consoleCoreMIDI: Package.Dependency = .package(path: "../../packages/ConsoleCoreMIDI")
let consoleAppKit: Package.Dependency = .package(path: "../../packages/ConsoleAppKit")

#if os(macOS)
let hardwareProducts: [Product] = [.executable(name: "XTouchSurfaceHardware", targets: ["XTouchSurfaceHardware"])]
let hardwareTargets: [Target] = [
    .executableTarget(name: "XTouchSurfaceHardware", dependencies: ["XTouchCompactCore", "CompactSimulatorTransport", .product(name: "SurfaceDeviceContracts", package: "ControlSurfaceKit"), .product(name: "SurfaceFeedbackPlanning", package: "ControlSurfaceKit")], linkerSettings: [.linkedFramework("CoreMIDI")]),
    .testTarget(name: "XTouchSurfaceHardwareTests", dependencies: ["XTouchSurfaceHardware", "XTouchCompactCore"]),
]
#else
let hardwareProducts: [Product] = []
let hardwareTargets: [Target] = []
#endif

let package = Package(
    name: "XTouchCompactDev",
    defaultLocalization: "en",
    platforms: [.macOS(.v14)],
    products: [
        .library(name: "XTouchCompactCore", targets: ["XTouchCompactCore"]),
        .executable(name: "XTouchCompactApp", targets: ["XTouchCompactApp"]),
        .executable(name: "XTouchSurfaceSimulator", targets: ["XTouchSurfaceSimulator"]),
        .executable(name: "XTouchRemoteMIDI", targets: ["XTouchRemoteMIDI"]),
    ] + hardwareProducts,
    dependencies: [surfacePlugins, controlSurfaceKit, consoleCoreMIDI, consoleAppKit],
    targets: [
        .target(name: "XTouchCompactCore", dependencies: [.product(name: "ConsoleCoreMIDI", package: "ConsoleCoreMIDI"), .product(name: "SurfaceFeedbackPlanning", package: "ControlSurfaceKit"), .product(name: "SurfaceDeviceContracts", package: "ControlSurfaceKit"), .product(name: "SurfaceBindingContext", package: "ControlSurfaceKit"), .product(name: "SurfaceControlContracts", package: "SurfacePlugins"), .product(name: "SurfacePluginContracts", package: "SurfacePlugins"), .product(name: "AgentPlugin", package: "SurfacePlugins"), .product(name: "RemoteToolContracts", package: "SurfacePlugins"), .product(name: "AgentRemoteBinding", package: "SurfacePlugins"), .product(name: "RobotPlugin", package: "SurfacePlugins"), .product(name: "RobotRemoteBinding", package: "SurfacePlugins"), .product(name: "ChassisPlugin", package: "SurfacePlugins"), .product(name: "ChassisRemoteBinding", package: "SurfacePlugins"), .product(name: "ParameterOutputPlugin", package: "SurfacePlugins"), .product(name: "OutputRemoteBinding", package: "SurfacePlugins"), .product(name: "ExampleParameterSets", package: "SurfacePlugins")]),
        .target(name: "CompactSimulatorTransport"),
        .target(name: "CompactRemoteMIDI"),
        .executableTarget(name: "XTouchRemoteMIDI", dependencies: ["CompactRemoteMIDI"],
                          linkerSettings: [.linkedFramework("CoreMIDI", .when(platforms: [.macOS]))]),
        .executableTarget(name: "XTouchSurfaceSimulator", dependencies: ["XTouchCompactCore", "CompactSimulatorTransport"]),
        .target(name: "XTouchCompactLocalization", resources: [.process("Resources")]),
        .executableTarget(name: "XTouchCompactApp", dependencies: ["XTouchCompactCore", "XTouchCompactLocalization", "CompactRemoteMIDI", .product(name: "ConsoleAppKit", package: "ConsoleAppKit"), .product(name: "SurfaceFeedbackPlanning", package: "ControlSurfaceKit"), .product(name: "SurfaceDeviceContracts", package: "ControlSurfaceKit"), .product(name: "SurfaceConnectionState", package: "ControlSurfaceKit")],
                          linkerSettings: [.linkedFramework("CoreMIDI", .when(platforms: [.macOS]))]),
        // Test-support code is not a dependency of any production product.
        .target(name: "XTouchFeedbackTestSupport", dependencies: ["XTouchCompactCore", .product(name: "SurfaceFeedbackPlanning", package: "ControlSurfaceKit"), .product(name: "SurfaceDeviceContracts", package: "ControlSurfaceKit"), .product(name: "SurfaceDeviceConformance", package: "ControlSurfaceKit")], path: "Tests/XTouchFeedbackTestSupport", swiftSettings: [.unsafeFlags(["-O", "-assert-config", "Debug"], .when(configuration: .debug))]),
        .testTarget(name: "XTouchCompactCoreTests", dependencies: ["XTouchFeedbackTestSupport", "XTouchCompactCore", .product(name: "SurfaceFeedbackPlanning", package: "ControlSurfaceKit"), .product(name: "SurfaceDeviceContracts", package: "ControlSurfaceKit"), .product(name: "SurfaceBindingContext", package: "ControlSurfaceKit"), .product(name: "SurfaceConnectionState", package: "ControlSurfaceKit"), .product(name: "SurfaceDeviceConformance", package: "ControlSurfaceKit")]),
        .testTarget(name: "CompactRemoteMIDITests", dependencies: ["CompactRemoteMIDI"]),
        .testTarget(name: "XTouchCompactLocalizationTests", dependencies: ["XTouchCompactLocalization"]),
        .testTarget(name: "XTouchCompactAppTests", dependencies: ["XTouchFeedbackTestSupport", "XTouchCompactApp", "XTouchCompactLocalization", .product(name: "SurfaceFeedbackPlanning", package: "ControlSurfaceKit"), .product(name: "SurfaceDeviceContracts", package: "ControlSurfaceKit"), .product(name: "SurfaceBindingContext", package: "ControlSurfaceKit"), .product(name: "SurfaceConnectionState", package: "ControlSurfaceKit"), .product(name: "SurfaceDeviceConformance", package: "ControlSurfaceKit")]),
    ] + hardwareTargets,
    swiftLanguageModes: [.v6]
)
