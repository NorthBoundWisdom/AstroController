import Foundation

/// Structured hardware endpoint matching predicate (replaces hardcoded per-device flags).
public struct MIDIDeviceMatcher: Equatable, Sendable {
    public let manufacturer: String
    public let models: [String]
    public let requirePhysical: Bool

    public init(manufacturer: String, models: [String], requirePhysical: Bool = true) {
        self.manufacturer = manufacturer
        self.models = models
        self.requirePhysical = requirePhysical
    }

    public func matches(manufacturer: String?, model: String?, isVirtual: Bool) -> Bool {
        if requirePhysical && isVirtual { return false }
        guard let manufacturer, manufacturer.caseInsensitiveCompare(self.manufacturer) == .orderedSame else {
            return false
        }
        guard let model else { return false }
        return models.contains { model.caseInsensitiveCompare($0) == .orderedSame }
    }
}
