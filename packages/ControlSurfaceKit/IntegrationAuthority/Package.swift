// swift-tools-version: 6.0
import PackageDescription

// Test infrastructure only: cross-checks ControlSurfaceKit against the in-tree BCR2000 reference adapter.
let package = Package(
    name: "IntegrationAuthority",
    platforms: [.macOS(.v14)],
    products: [.executable(name: "AuthorityBridge", targets: ["AuthorityBridge"])],
    dependencies: [.package(path: "../../../devices/bcr2000")],
    targets: [.executableTarget(name: "AuthorityBridge", dependencies: [
        .product(name: "BCRSurfaceDomain", package: "bcr2000")
    ])],
    swiftLanguageModes: [.v6]
)
