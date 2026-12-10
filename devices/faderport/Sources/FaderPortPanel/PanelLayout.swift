import FaderPortAdapter

public enum FaderPortPanelGroup: String, CaseIterable, Sendable {
    case channel, automation, navTop, navBottom, navArrows, transportTop, transportBottom, encoder
}

public enum FaderPortPanelLight: Sendable { case amber, green, red, blue, white, rgb }

public struct FaderPortPanelKey: Identifiable, Equatable, Sendable {
    public let id: String
    public let label: String
    public let secondaryLabel: String?
    public let group: FaderPortPanelGroup
    public let light: FaderPortPanelLight
    public let address: UInt8
    public var button: FaderPortButton { FaderPortButton(rawValue: address)! }
}

/// Physical front-panel button layout of the PreSonus FaderPort v2 (2018 single-fader model),
/// matching the hardware faceplate legends and documented Native/MCU MIDI note addresses.
public enum FaderPortPanelLayout {
    public static let keys: [FaderPortPanelKey] = {
        let rows: [(FaderPortPanelGroup, [(String, String?, FaderPortPanelLight, FaderPortButton)])] = [
            (
                .channel,
                [
                    ("Solo", "Solo Clear", .amber, .solo),
                    ("Mute", "Mute Clear", .red, .mute),
                    ("Arm", "Arm All", .red, .arm),
                    ("SHIFT", nil, .amber, .shift)
                ]
            ),
            (
                .automation,
                [
                    ("Bypass", "Bypass All", .rgb, .bypass),
                    ("Touch", "Latch", .rgb, .touch),
                    ("Write", "Trim", .rgb, .write),
                    ("Read", "Off", .rgb, .read)
                ]
            ),
            (
                .navArrows,
                [
                    ("Prev", "Undo", .blue, .prev),
                    ("Next", "Redo", .blue, .next)
                ]
            ),
            (
                .encoder,
                [
                    ("Push", nil, .blue, .encoderPush)
                ]
            ),
            (
                .navTop,
                [
                    ("Link", "Lock", .rgb, .link),
                    ("Pan", "Flip", .rgb, .pan),
                    ("Channel", "Lock", .rgb, .channel),
                    ("Scroll", "Zoom", .rgb, .scroll)
                ]
            ),
            (
                .navBottom,
                [
                    ("Master", "F1", .amber, .master),
                    ("Click", "F2", .green, .click),
                    ("Section", "F3", .blue, .section),
                    ("Marker", "F4", .blue, .marker)
                ]
            ),
            (
                .transportTop,
                [
                    ("Loop", nil, .blue, .loop),
                    ("Rew", nil, .green, .rewind),
                    ("Fwd", nil, .green, .fastForward)
                ]
            ),
            (
                .transportBottom,
                [
                    ("Stop", nil, .amber, .stop),
                    ("Play", nil, .green, .play),
                    ("Rec", nil, .red, .record)
                ]
            )
        ]
        return rows.flatMap { group, entries in
            entries.map { label, secondary, light, button in
                FaderPortPanelKey(
                    id: "\(group.rawValue).\(label)", label: label, secondaryLabel: secondary,
                    group: group, light: light, address: button.rawValue
                )
            }
        }
    }()

    public static func keys(in group: FaderPortPanelGroup) -> [FaderPortPanelKey] { keys.filter { $0.group == group } }
    public static func key(at address: UInt8) -> FaderPortPanelKey? { keys.first { $0.address == address } }
    public static var backlitKeys: [FaderPortPanelKey] { keys.filter { $0.button.hasLED } }
}
