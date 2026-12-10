#if os(macOS)
    import ConsoleAppKit
    import FaderPortAdapter
    import FaderPortPanel
    import FaderPortSimulator
    import SwiftUI

    private func selectionStroke(_ selected: Bool, radius: CGFloat = 5) -> some View {
        RoundedRectangle(cornerRadius: radius)
            .stroke(selected ? Theme.selection : Color.black.opacity(0.45), lineWidth: selected ? 2 : 1)
    }

    /// Press, release, selection and the light menu shared by every key shape.
    private struct KeyBehavior: ViewModifier {
        let model: AppModel
        let key: FaderPortPanelKey
        @Binding var pressing: Bool

        func body(content: Content) -> some View {
            let light = model.console.shown.buttonLEDs[key.address] ?? .off
            content
                .contentShape(Rectangle())
                .gesture(
                    DragGesture(minimumDistance: 0)
                        .onChanged { _ in
                            guard !pressing else { return }
                            pressing = true
                            model.selection = .key(key.address)
                            model.act(.button(key.address, pressed: true))
                        }
                        .onEnded { _ in
                            pressing = false
                            model.act(.button(key.address, pressed: false))
                        }
                )
                .contextMenu {
                    if key.button.hasLED {
                        ForEach([("熄灭", FaderPortButtonLED.off), ("点亮", .on), ("闪烁", .flash)], id: \.0) { name, state in
                            Button(name) { model.show(.buttonLED(key.button, state)) }
                        }
                        if model.mode.supportsRGB && key.button.supportsRGB {
                            Divider()
                            ForEach(
                                [
                                    ("红", FaderPortRGB.red), ("绿", .green), ("蓝", .blue),
                                    ("青", .cyan), ("琥珀", .amber), ("紫红", .magenta), ("白", .white)
                                ], id: \.0
                            ) { name, rgb in
                                Button("RGB：\(name)") {
                                    model.showRGB(key.button, rgb)
                                    model.show(.buttonLED(key.button, .on))
                                }
                            }
                        }
                    }
                }
                .accessibilityElement(children: .ignore)
                .accessibilityIdentifier("button.\(key.address)")
                .accessibilityLabel("B\(key.address) \(model.controlLabel(key.button.elementID)?.name ?? key.label)")
                .accessibilityValue(light == .on ? "点亮" : light == .flash ? "闪烁" : "熄灭")
                .accessibilityAddTraits(.isButton)
                .help("操作 0x\(String(format: "%02X", key.address)) (\(key.address)) · \(key.label)")
                .opacity(model.panelOpacity(for: key.button.elementID))
        }
    }

    /// Rectangular backlit PreSonus button cap with integrated label and white-boxed shift legend underneath.
    struct KeyCell: View {
        let model: AppModel
        let key: FaderPortPanelKey
        var size = CGSize(width: 60, height: 30)
        @State private var pressing = false

        private var light: FaderPortButtonLED { model.console.shown.buttonLEDs[key.address] ?? .off }
        private var lit: Bool { light == .on || (light == .flash && model.blink) }
        private var down: Bool { pressing || model.console.pressed.contains(key.button.elementID) }
        private var isShift: Bool { key.button == .shift }

        var body: some View {
            let rgb = model.mode.supportsRGB ? model.console.shown.buttonRGB[key.address] : nil
            let color = Theme.led(key.light, rgb: rgb)
            let label = model.controlLabel(key.button.elementID)
            let cap = RoundedRectangle(cornerRadius: 4)
            let selected = model.selection == .key(key.address)
            VStack(spacing: 4) {
                cap.fill(Color(white: 0.08))
                    .overlay {
                        if isShift {
                            cap.fill(lit ? color : Color(red: 0.56, green: 0.44, blue: 0.34))
                                .overlay {
                                    RoundedRectangle(cornerRadius: 3)
                                        .fill(Color(white: 0.12))
                                        .padding(4)
                                }
                                .shadow(color: lit ? color.opacity(0.85) : .clear, radius: lit ? 6 : 0)
                                .padding(1.5)
                        } else {
                            cap.fill(
                                lit
                                    ? AnyShapeStyle(
                                        LinearGradient(
                                            colors: [color.opacity(0.96), color.opacity(0.76)],
                                            startPoint: .top, endPoint: .bottom
                                        )
                                    )
                                    : AnyShapeStyle(
                                        LinearGradient(
                                            colors: [Color(white: 0.72), Color(white: 0.62)],
                                            startPoint: .top, endPoint: .bottom
                                        )
                                    )
                            )
                            .overlay { cap.strokeBorder(lit ? color : Color(white: 0.80), lineWidth: 0.7) }
                            .shadow(color: lit ? color.opacity(0.82) : .black.opacity(0.5), radius: lit ? 6 : 1)
                            .padding(1.5)
                        }
                    }
                    .overlay {
                        Text(label?.name ?? key.label)
                            .font(.system(size: 10, weight: .semibold, design: .rounded))
                            .foregroundStyle(isShift ? Color(red: 0.92, green: 0.78, blue: 0.62) : Color(white: 0.08))
                            .lineLimit(1)
                            .minimumScaleFactor(0.75)
                            .padding(.horizontal, 4)
                    }
                    .overlay {
                        cap.strokeBorder(
                            selected ? Theme.selection : Color.black.opacity(0.55),
                            lineWidth: selected ? 2 : 1
                        )
                    }
                    .overlay(alignment: .topLeading) {
                        if let tag = label?.color { Circle().fill(tag.color).frame(width: 5, height: 5).padding(3) }
                    }
                    .overlay(alignment: .bottomTrailing) {
                        if model.showAddresses {
                            Text(String(format: "%02X", key.address))
                                .font(.system(size: 6.5, weight: .bold, design: .monospaced))
                                .foregroundStyle(isShift ? Color.white.opacity(0.55) : Color.black.opacity(0.5))
                                .padding(.trailing, 3).padding(.bottom, 2)
                        }
                    }
                    .frame(width: size.width, height: size.height)
                    .brightness(down ? -0.14 : 0)
                    .scaleEffect(down ? 0.95 : 1)

                if let secondary = key.secondaryLabel {
                    Text(secondary)
                        .font(.system(size: 7.5, weight: .semibold))
                        .foregroundStyle(Color(white: 0.12))
                        .lineLimit(1)
                        .minimumScaleFactor(0.75)
                        .frame(width: size.width - 2, height: 12)
                        .background(Color(white: 0.84), in: RoundedRectangle(cornerRadius: 2))
                } else {
                    Spacer().frame(height: 12)
                }
            }
            .modifier(KeyBehavior(model: model, key: key, pressing: $pressing))
        }
    }

    /// Pentagon arrow-shaped Prev / Next buttons flanking the blue Session Navigator knob.
    struct ArrowKeyCell: View {
        let model: AppModel
        let key: FaderPortPanelKey
        let pointingLeft: Bool
        @State private var pressing = false

        private var light: FaderPortButtonLED { model.console.shown.buttonLEDs[key.address] ?? .off }
        private var lit: Bool { light == .on || (light == .flash && model.blink) }
        private var down: Bool { pressing || model.console.pressed.contains(key.button.elementID) }

        var body: some View {
            let color = Theme.led(key.light)
            let label = model.controlLabel(key.button.elementID)
            let shape = ArrowButtonShape(pointingLeft: pointingLeft)
            let selected = model.selection == .key(key.address)
            VStack(spacing: 4) {
                shape
                    .fill(
                        lit
                            ? AnyShapeStyle(color.opacity(0.94))
                            : AnyShapeStyle(
                                LinearGradient(
                                    colors: [Color(white: 0.72), Color(white: 0.62)],
                                    startPoint: .top, endPoint: .bottom
                                )
                            )
                    )
                    .overlay {
                        shape.stroke(
                            selected ? Theme.selection : Color.black.opacity(0.55),
                            lineWidth: selected ? 2 : 1
                        )
                    }
                    .shadow(color: lit ? color.opacity(0.85) : .black.opacity(0.5), radius: lit ? 6 : 1)
                    .overlay {
                        Text(label?.name ?? key.label)
                            .font(.system(size: 10, weight: .semibold, design: .rounded))
                            .foregroundStyle(Color(white: 0.08))
                            .offset(x: pointingLeft ? 3 : -3)
                    }
                    .overlay(alignment: .bottomTrailing) {
                        if model.showAddresses {
                            Text(String(format: "%02X", key.address))
                                .font(.system(size: 6.5, weight: .bold, design: .monospaced))
                                .foregroundStyle(Color.black.opacity(0.48))
                                .padding(.trailing, pointingLeft ? 4 : 12).padding(.bottom, 2)
                        }
                    }
                    .frame(width: 60, height: 30)
                    .brightness(down ? -0.14 : 0)
                    .scaleEffect(down ? 0.95 : 1)

                if let secondary = key.secondaryLabel {
                    Text(secondary)
                        .font(.system(size: 7.5, weight: .semibold))
                        .foregroundStyle(Color(white: 0.12))
                        .frame(width: 44, height: 12)
                        .background(Color(white: 0.84), in: RoundedRectangle(cornerRadius: 2))
                }
            }
            .modifier(KeyBehavior(model: model, key: key, pressing: $pressing))
        }
    }

    private struct ArrowButtonShape: Shape {
        let pointingLeft: Bool

        func path(in rect: CGRect) -> Path {
            let tip: CGFloat = 13
            let r: CGFloat = 3
            return Path { p in
                if pointingLeft {
                    p.move(to: CGPoint(x: rect.minX, y: rect.midY))
                    p.addLine(to: CGPoint(x: rect.minX + tip, y: rect.minY))
                    p.addLine(to: CGPoint(x: rect.maxX - r, y: rect.minY))
                    p.addQuadCurve(
                        to: CGPoint(x: rect.maxX, y: rect.minY + r),
                        control: CGPoint(x: rect.maxX, y: rect.minY)
                    )
                    p.addLine(to: CGPoint(x: rect.maxX, y: rect.maxY - r))
                    p.addQuadCurve(
                        to: CGPoint(x: rect.maxX - r, y: rect.maxY),
                        control: CGPoint(x: rect.maxX, y: rect.maxY)
                    )
                    p.addLine(to: CGPoint(x: rect.minX + tip, y: rect.maxY))
                    p.closeSubpath()
                } else {
                    p.move(to: CGPoint(x: rect.maxX, y: rect.midY))
                    p.addLine(to: CGPoint(x: rect.maxX - tip, y: rect.minY))
                    p.addLine(to: CGPoint(x: rect.minX + r, y: rect.minY))
                    p.addQuadCurve(
                        to: CGPoint(x: rect.minX, y: rect.minY + r),
                        control: CGPoint(x: rect.minX, y: rect.minY)
                    )
                    p.addLine(to: CGPoint(x: rect.minX, y: rect.maxY - r))
                    p.addQuadCurve(
                        to: CGPoint(x: rect.minX + r, y: rect.maxY),
                        control: CGPoint(x: rect.minX, y: rect.maxY)
                    )
                    p.addLine(to: CGPoint(x: rect.maxX - tip, y: rect.maxY))
                    p.closeSubpath()
                }
            }
        }
    }

    /// Iconic circular PreSonus FaderPort v2 transport buttons (Loop, Rew, Fwd, Stop, large Play/Pause, Rec).
    struct CircleTransportKey: View {
        let model: AppModel
        let key: FaderPortPanelKey
        let symbol: String
        var diameter: CGFloat = 52
        @State private var pressing = false

        var body: some View {
            let light = model.console.shown.buttonLEDs[key.address] ?? .off
            let lit = light == .on || (light == .flash && model.blink)
            let down = pressing || model.console.pressed.contains(key.button.elementID)
            let color = Theme.led(key.light)
            let selected = model.selection == .key(key.address)
            ZStack {
                Circle()
                    .fill(Color(white: 0.06))
                    .frame(width: diameter, height: diameter)
                Circle()
                    .fill(
                        lit
                            ? AnyShapeStyle(
                                RadialGradient(
                                    colors: [color.opacity(0.98), color.opacity(0.75)],
                                    center: .center, startRadius: 2, endRadius: diameter * 0.55
                                )
                            )
                            : AnyShapeStyle(
                                LinearGradient(
                                    colors: [Color(white: 0.72), Color(white: 0.58)],
                                    startPoint: .top, endPoint: .bottom
                                )
                            )
                    )
                    .overlay {
                        Circle().strokeBorder(lit ? color : Color(white: 0.80), lineWidth: 0.8)
                    }
                    .shadow(color: lit ? color.opacity(0.88) : .black.opacity(0.55), radius: lit ? 8 : 2)
                    .padding(2)
                Image(systemName: symbol)
                    .font(.system(size: diameter > 60 ? 22 : 15, weight: .bold))
                    .foregroundStyle(key
                        .button == .record ? Color(red: 0.45, green: 0.06, blue: 0.08) : Color(white: 0.10))
                if model.showAddresses {
                    Text(String(format: "%02X", key.address))
                        .font(.system(size: 7, weight: .bold, design: .monospaced))
                        .foregroundStyle(Color.black.opacity(0.55))
                        .offset(y: diameter * 0.33)
                }
            }
            .overlay {
                if selected { Circle().strokeBorder(Theme.selection, lineWidth: 2) }
            }
            .frame(width: diameter, height: diameter)
            .brightness(down ? -0.14 : 0)
            .scaleEffect(down ? 0.94 : 1)
            .modifier(KeyBehavior(model: model, key: key, pressing: $pressing))
        }
    }

    /// The signature bright-blue PreSonus Session Navigator push rotary encoder.
    struct EncoderCell: View {
        let model: AppModel
        @State private var detents = 0
        @State private var pushing = false
        private var push: FaderPortPanelKey? { FaderPortPanelLayout.keys(in: .encoder).first }

        var body: some View {
            let down = pushing || (push.map { model.console.pressed.contains($0.button.elementID) } ?? false)
            ZStack {
                Circle()
                    .fill(Color(white: 0.04))
                    .shadow(color: .black.opacity(0.72), radius: 6, y: 4)
                Circle()
                    .fill(
                        RadialGradient(
                            colors: [
                                Color(red: 0.34, green: 0.74, blue: 1.0),
                                Color(red: 0.10, green: 0.50, blue: 0.88),
                                Color(red: 0.04, green: 0.25, blue: 0.52)
                            ],
                            center: UnitPoint(x: 0.36, y: 0.30),
                            startRadius: 2, endRadius: 38
                        )
                    )
                    .overlay {
                        Circle().strokeBorder(Color(red: 0.48, green: 0.80, blue: 1.0).opacity(0.42), lineWidth: 0.9)
                    }
                    .padding(4)
                    .scaleEffect(down ? 0.93 : 1)
                Capsule()
                    .fill(Color.white.opacity(0.75))
                    .frame(width: 2.5, height: 9)
                    .offset(y: -19)
                    .rotationEffect(.degrees(Double(model.console.encoderTicks) * 15))
                if model.showAddresses, let push {
                    Text(String(format: "%02X", push.address))
                        .font(.system(size: 8, weight: .bold, design: .monospaced))
                        .foregroundStyle(Color.white.opacity(0.8))
                }
            }
            .overlay { if model.selection == .encoder { Circle().strokeBorder(Theme.selection, lineWidth: 2) } }
            .contentShape(Circle())
            .gesture(
                DragGesture(minimumDistance: 0)
                    .onChanged { drag in
                        model.selection = .encoder
                        let target = Int((-drag.translation.height / 9).rounded(.towardZero))
                        if target != 0, pushing, let push {
                            pushing = false
                            model.act(.button(push.address, pressed: false))
                        }
                        if target == 0, detents == 0, !pushing, abs(drag.translation.height) < 2, let push {
                            pushing = true
                            model.act(.button(push.address, pressed: true))
                        }
                        while detents != target {
                            let clockwise = target > detents
                            detents += clockwise ? 1 : -1
                            model.act(.encoder(clockwise: clockwise))
                        }
                    }
                    .onEnded { _ in
                        if pushing, let push { model.act(.button(push.address, pressed: false)) }
                        pushing = false
                        detents = 0
                    }
            )
            .help("上下拖动转动蓝色旋钮，原地点按是按压 (0x20)")
            .accessibilityIdentifier("encoder")
            .accessibilityValue("\(model.console.encoderTicks)")
            .modifier(ControlMark(model: model, id: "encoder.turn"))
        }
    }

    /// The 100 mm touch-sensitive motorized fader matching the hardware plate proportions and nonlinear dB scale.
    struct FaderCell: View {
        let model: AppModel
        @State private var dragging = false
        private let width: CGFloat = 76
        private let height: CGFloat = 466
        private let topPad: CGFloat = 34
        private let travel: CGFloat = 330
        private let cap: CGFloat = 62
        private let slotOffsetX: CGFloat = -4
        /// Nonlinear dB scale matching the PreSonus FaderPort v2 faceplate markings.
        private static let marks: [(String, CGFloat, Bool)] = [
            ("10", 0.00, true), ("5", 0.125, true), ("U", 0.265, true), ("5", 0.415, true),
            ("10", 0.555, true), ("20", 0.695, true), ("30", 0.815, true),
            ("40", 0.895, true), ("50", 0.935, false), ("60", 0.968, false), ("∞", 1.00, false)
        ]

        var body: some View {
            let position = model.console.faderPosition
            let touched = model.console.faderTouched == true
            ZStack(alignment: .top) {
                scale
                track
                if let position {
                    capView(known: true, touched: touched).offset(y: offset(for: position))
                }
                if let target = model.console.faderGhostPosition {
                    capView(known: false, touched: false)
                        .offset(y: offset(for: target))
                        .accessibilityElement(children: .ignore)
                        .accessibilityIdentifier("fader.ghost")
                        .accessibilityLabel(
                            model.console.sentFaderTarget == target ? "已发送目标 \(target)" : "召回目标 \(target)"
                        )
                }
            }
            .frame(width: width, height: height)
            .contentShape(Rectangle())
            .gesture(
                DragGesture(minimumDistance: 0)
                    .onChanged { drag in
                        if !dragging {
                            dragging = true
                            model.selection = .fader
                            if model.link == .mock { model.act(.touch(true)) }
                        }
                        let fraction = 1 - (drag.location.y - topPad - cap / 2) / travel
                        let clamped = max(0, min(1, fraction))
                        let value = UInt16((clamped * Double(FaderPortMIDIProfile.faderMaximum)).rounded())
                        if model.link == .mock {
                            if value != model.console.faderPosition { model.act(.fader(value)) }
                        } else if abs(drag.translation.height) >= 2 {
                            model.recallTarget = Double(value)
                        }
                    }
                    .onEnded { _ in
                        if model.link == .mock { model.act(.touch(false)) }
                        dragging = false
                    }
            )
            .overlay { if model.selection == .fader { selectionStroke(true, radius: 6) } }
            .help(model.link == .mock ? "拖动模拟 14-bit 电动推子" : "拖动编辑召回目标，点击「发送位置」提交")
            .accessibilityIdentifier("fader")
            .accessibilityValue(position.map { String($0) } ?? "—")
            .modifier(ControlMark(model: model, id: "fader"))
        }

        private func offset(for position: UInt16) -> CGFloat {
            topPad + travel * (1 - CGFloat(position) / CGFloat(FaderPortMIDIProfile.faderMaximum))
        }

        private var track: some View {
            Capsule().fill(Color(white: 0.04))
                .overlay { Capsule().strokeBorder(Color.black.opacity(0.65), lineWidth: 0.8) }
                .frame(width: 7, height: travel + 56)
                .padding(.top, topPad + 6)
                .offset(x: slotOffsetX)
        }

        private var scale: some View {
            Canvas { context, size in
                let middle = size.width / 2 + slotOffsetX
                let top = topPad + cap / 2
                context.draw(
                    Text("dB").font(.system(size: 8.5, weight: .bold)).foregroundColor(Color(white: 0.92)),
                    at: CGPoint(x: middle + 16, y: top - 20), anchor: .leading
                )
                for (index, mark) in Self.marks.enumerated() {
                    let y = top + travel * mark.1
                    let isUnity = mark.0 == "U"
                    if isUnity {
                        context.fill(
                            Path(CGRect(x: middle - 19, y: y - 2.5, width: 13, height: 5)),
                            with: .color(.white)
                        )
                        context.fill(Path(CGRect(x: middle + 6, y: y - 2.5, width: 6, height: 5)), with: .color(.white))
                    } else {
                        context.fill(
                            Path(CGRect(x: middle - 17, y: y - 0.6, width: 11, height: 1.2)),
                            with: .color(Color(white: 0.84))
                        )
                        if mark.2 {
                            context.fill(
                                Path(CGRect(x: middle + 6, y: y - 0.6, width: 7, height: 1.2)),
                                with: .color(Color(white: 0.84))
                            )
                        }
                    }
                    context.draw(
                        Text(mark.0).font(.system(size: 8, weight: isUnity ? .bold : .semibold))
                            .foregroundColor(Color(white: 0.94)),
                        at: CGPoint(x: middle + 16, y: y), anchor: .leading
                    )
                    guard index + 1 < Self.marks.count else { continue }
                    let next = top + travel * Self.marks[index + 1].1
                    let substeps = (next - y) > 22 ? 5 : (next - y) > 12 ? 3 : 2
                    for step in 1 ..< substeps {
                        let minor = y + (next - y) * CGFloat(step) / CGFloat(substeps)
                        context.fill(
                            Path(CGRect(x: middle - 14, y: minor - 0.35, width: 8, height: 0.7)),
                            with: .color(Color(white: 0.78))
                        )
                    }
                }
            }
            .frame(width: width, height: height)
        }

        private func capView(known: Bool, touched: Bool) -> some View {
            RoundedRectangle(cornerRadius: 3.5)
                .fill(
                    known
                        ? AnyShapeStyle(
                            LinearGradient(
                                stops: [
                                    .init(color: Color(white: 0.86), location: 0),
                                    .init(color: Color(white: 0.62), location: 0.16),
                                    .init(color: Color(white: 0.96), location: 0.38),
                                    .init(color: Color(white: 0.42), location: 0.50),
                                    .init(color: Color(white: 0.94), location: 0.64),
                                    .init(color: Color(white: 0.56), location: 0.86),
                                    .init(color: Color(white: 0.82), location: 1)
                                ], startPoint: .top, endPoint: .bottom
                            )
                        ) : AnyShapeStyle(Color.clear)
                )
                .overlay { Rectangle().fill(Color.black.opacity(known ? 0.72 : 0)).frame(height: 1.6) }
                .overlay {
                    RoundedRectangle(cornerRadius: 3.5)
                        .stroke(
                            touched ? Theme.touch : Color(white: known ? 0.22 : 0.84),
                            style: StrokeStyle(lineWidth: touched ? 2.5 : 1.1, dash: known ? [] : [4, 3])
                        )
                }
                .shadow(color: .black.opacity(known ? 0.70 : 0), radius: 4, y: 3)
                .frame(width: 34, height: cap)
                .offset(x: slotOffsetX)
        }
    }

    private struct ControlMark: ViewModifier {
        let model: AppModel
        let id: String

        func body(content: Content) -> some View {
            content.overlay(alignment: .topLeading) {
                if let tag = model.controlLabel(id)?.color {
                    Circle().fill(tag.color).frame(width: 6, height: 6).padding(3).allowsHitTesting(false)
                }
            }
            .opacity(model.panelOpacity(for: id))
        }
    }
#endif
