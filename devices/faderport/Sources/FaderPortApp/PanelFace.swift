#if os(macOS)
    import FaderPortPanel
    import SwiftUI

    /// Front-panel rendering proportioned directly after the PreSonus FaderPort v2 faceplate photo.
    struct SurfacePanelView: View {
        let model: AppModel
        static let naturalSize = CGSize(width: 472, height: 678)

        var body: some View {
            ZStack(alignment: .topLeading) {
                chassis
                PanelSilkscreen().allowsHitTesting(false)

                // Left column: full-height gray fader strip aligned with Solo top and Stop bottom
                place(44, 110, 76, 466) { FaderCell(model: model) }

                // Right upper rows: Channel (Solo / Mute / Arm / SHIFT) and Automation (Bypass / Touch / Write / Read)
                place(154, 110, 276, 52) { keyRow(.channel) }
                place(154, 174, 276, 52) { keyRow(.automation) }

                // Middle Session Navigator framed block:
                // Upper half: < Prev | Blue Push Knob | Next >
                let arrows = FaderPortPanelLayout.keys(in: .navArrows)
                if arrows.count == 2 {
                    place(176, 250, 60, 52) { ArrowKeyCell(model: model, key: arrows[0], pointingLeft: true) }
                    place(348, 250, 60, 52) { ArrowKeyCell(model: model, key: arrows[1], pointingLeft: false) }
                }
                place(255, 238, 74, 74) { EncoderCell(model: model) }

                // Lower half of Session Navigator block: Link/Pan/Channel/Scroll & Master/Click/Section/Marker
                place(154, 330, 276, 52) { keyRow(.navTop) }
                place(154, 386, 276, 52) { keyRow(.navBottom) }

                // Bottom circular Transport cluster matching the real faceplate
                let topTransport = FaderPortPanelLayout.keys(in: .transportTop)
                if topTransport.count == 3 {
                    place(196, 466, 54, 54) {
                        CircleTransportKey(model: model, key: topTransport[0], symbol: "repeat", diameter: 52)
                    }
                    place(268, 466, 54, 54) {
                        CircleTransportKey(model: model, key: topTransport[1], symbol: "backward.fill", diameter: 52)
                    }
                    place(340, 466, 54, 54) {
                        CircleTransportKey(model: model, key: topTransport[2], symbol: "forward.fill", diameter: 52)
                    }
                }
                let bottomTransport = FaderPortPanelLayout.keys(in: .transportBottom)
                if bottomTransport.count == 3 {
                    place(162, 534, 54, 54) {
                        CircleTransportKey(model: model, key: bottomTransport[0], symbol: "stop.fill", diameter: 52)
                    }
                    place(254, 548, 74, 74) {
                        CircleTransportKey(
                            model: model,
                            key: bottomTransport[1],
                            symbol: "playpause.fill",
                            diameter: 72
                        )
                    }
                    place(372, 534, 54, 54) {
                        CircleTransportKey(model: model, key: bottomTransport[2], symbol: "circle.fill", diameter: 52)
                    }
                }
            }
            .frame(width: Self.naturalSize.width, height: Self.naturalSize.height)
        }

        private var chassis: some View {
            let shell = RoundedRectangle(cornerRadius: 20)
            return
                shell
                    .fill(
                        LinearGradient(
                            stops: [
                                .init(color: Color(white: 0.13), location: 0),
                                .init(color: Color(white: 0.10), location: 0.08),
                                .init(color: Color(white: 0.075), location: 0.92),
                                .init(color: Color(white: 0.055), location: 1)
                            ], startPoint: .top, endPoint: .bottom
                        )
                    )
                    .overlay {
                        shell.strokeBorder(
                            LinearGradient(
                                colors: [Color.white.opacity(0.24), Color.black.opacity(0.75)],
                                startPoint: .topLeading, endPoint: .bottomTrailing
                            ),
                            lineWidth: 2
                        )
                    }
                    .shadow(color: .black.opacity(0.62), radius: 12, y: 6)
                    .allowsHitTesting(false)
        }

        private func keyRow(_ group: FaderPortPanelGroup) -> some View {
            HStack(spacing: 12) {
                ForEach(FaderPortPanelLayout.keys(in: group)) { key in
                    KeyCell(model: model, key: key, size: CGSize(width: 60, height: 30))
                }
            }
        }

        private func place<Content: View>(
            _ x: CGFloat, _ y: CGFloat, _ width: CGFloat, _ height: CGFloat, @ViewBuilder content: () -> Content
        ) -> some View {
            content().frame(width: width, height: height).position(x: x + width / 2, y: y + height / 2)
        }
    }

    /// Faceplate silkscreen: PreSonus logo, FADERPORT Production Controller title, screws,
    /// gray fader plate, two-tone Session Navigator block with subtle knob scoop, and RTZ bracket.
    private struct PanelSilkscreen: View {
        var body: some View {
            Canvas { context, size in
                // Gray metallic fader plate aligned with Solo top and Stop bottom
                let faderPlate = CGRect(x: 44, y: 110, width: 76, height: 466)
                context.fill(
                    Path(roundedRect: faderPlate, cornerRadius: 6),
                    with: .linearGradient(
                        Gradient(colors: [
                            Color(red: 0.43, green: 0.46, blue: 0.49),
                            Color(red: 0.35, green: 0.38, blue: 0.41)
                        ]),
                        startPoint: CGPoint(x: faderPlate.minX, y: faderPlate.minY),
                        endPoint: CGPoint(x: faderPlate.maxX, y: faderPlate.maxY)
                    )
                )
                context.stroke(
                    Path(roundedRect: faderPlate, cornerRadius: 6),
                    with: .color(Color.white.opacity(0.14)), lineWidth: 1
                )

                // Two-tone Session Navigator framed box with subtle recessed arc beneath the blue knob
                let navOuter = CGRect(x: 146, y: 230, width: 292, height: 214)
                context.fill(Path(roundedRect: navOuter, cornerRadius: 6), with: .color(Color(white: 0.14)))
                let navLower = Path { p in
                    let y: CGFloat = 314
                    let r: CGFloat = 6
                    let cx: CGFloat = 292
                    p.move(to: CGPoint(x: navOuter.minX, y: y))
                    p.addLine(to: CGPoint(x: cx - 44, y: y))
                    p.addQuadCurve(to: CGPoint(x: cx + 44, y: y), control: CGPoint(x: cx, y: y + 20))
                    p.addLine(to: CGPoint(x: navOuter.maxX, y: y))
                    p.addLine(to: CGPoint(x: navOuter.maxX, y: navOuter.maxY - r))
                    p.addQuadCurve(
                        to: CGPoint(x: navOuter.maxX - r, y: navOuter.maxY),
                        control: CGPoint(x: navOuter.maxX, y: navOuter.maxY)
                    )
                    p.addLine(to: CGPoint(x: navOuter.minX + r, y: navOuter.maxY))
                    p.addQuadCurve(
                        to: CGPoint(x: navOuter.minX, y: navOuter.maxY - r),
                        control: CGPoint(x: navOuter.minX, y: navOuter.maxY)
                    )
                    p.closeSubpath()
                }
                context.fill(navLower, with: .color(Color(red: 0.38, green: 0.41, blue: 0.44)))
                context.stroke(
                    Path(roundedRect: navOuter, cornerRadius: 6),
                    with: .color(Color.white.opacity(0.24)), lineWidth: 1.2
                )

                // Perimeter hex chassis screws (fader screws sit inside FaderCell over the gray plate)
                let screws: [CGPoint] = [
                    CGPoint(x: 24, y: 28), CGPoint(x: size.width - 24, y: 28),
                    CGPoint(x: 24, y: 312), CGPoint(x: size.width - 24, y: 312),
                    CGPoint(x: 24, y: 598), CGPoint(x: size.width - 24, y: 598),
                    CGPoint(x: 78, y: 128), CGPoint(x: 78, y: 558)
                ]
                for point in screws {
                    let outer = Path(ellipseIn: CGRect(x: point.x - 6, y: point.y - 6, width: 12, height: 12))
                    let inner = Path(ellipseIn: CGRect(x: point.x - 2.6, y: point.y - 2.6, width: 5.2, height: 5.2))
                    context.fill(outer, with: .color(Color(white: 0.14)))
                    context.stroke(outer, with: .color(Color.white.opacity(0.14)), lineWidth: 0.8)
                    context.fill(inner, with: .color(Color(white: 0.04)))
                }

                // PreSonus brand (top-left) and FADERPORT Production Controller (top-right)
                let brand = Text("PreSonus")
                    .font(.system(size: 18, weight: .bold, design: .rounded))
                    .italic()
                    .foregroundColor(Color(white: 0.92))
                context.draw(brand, at: CGPoint(x: 48, y: 58), anchor: .leading)

                let title = Text("FADERPORT")
                    .font(.system(size: 17, weight: .bold, design: .rounded))
                    .tracking(1.2)
                    .foregroundColor(Color(white: 0.92))
                context.draw(title, at: CGPoint(x: 290, y: 50), anchor: .leading)

                let subtitle = Text("Production Controller")
                    .font(.system(size: 10.5, weight: .medium))
                    .foregroundColor(Color(white: 0.72))
                context.draw(subtitle, at: CGPoint(x: 290, y: 67), anchor: .leading)

                // RTZ bracket below Rew & Fwd circular keys
                let rtz = Path { p in
                    p.move(to: CGPoint(x: 295, y: 525))
                    p.addLine(to: CGPoint(x: 295, y: 534))
                    p.addLine(to: CGPoint(x: 315, y: 534))
                    p.move(to: CGPoint(x: 347, y: 534))
                    p.addLine(to: CGPoint(x: 367, y: 534))
                    p.addLine(to: CGPoint(x: 367, y: 525))
                }
                context.stroke(rtz, with: .color(Color(white: 0.72)), lineWidth: 1.2)
                context.draw(
                    Text("RTZ").font(.system(size: 9, weight: .bold)).foregroundColor(Color(white: 0.80)),
                    at: CGPoint(x: 331, y: 534)
                )
            }
            .accessibilityHidden(true)
        }
    }
#endif
