// SPDX-License-Identifier: MIT
// Aurora: large soft glows drifting behind translucent ribbons of colour; the hues turn slowly.
import QtQuick
import QtQuick.Shapes

Rectangle {
    id: root
    color: "#03040b"

    property real t: 0              // seconds
    property real baseHue: 0.47     // starts in teal and green, like the Chameleon icons
    NumberAnimation on t { from: 0; to: 36000; duration: 36000 * 1000; loops: Animation.Infinite }

    Repeater {
        model: 5
        delegate: Shape {
            id: glow
            required property int index
            readonly property real size: Math.max(root.width, root.height) * (0.5 + 0.12 * (index % 3))
            readonly property real hue: (root.baseHue + index * 0.11 + root.t * 0.004) % 1
            x: root.width * (0.5 + 0.38 * Math.sin(root.t * (0.05 + index * 0.011) + index * 1.7)) - size / 2
            y: root.height * (0.5 + 0.34 * Math.cos(root.t * (0.04 + index * 0.013) + index * 2.3)) - size / 2
            width: size
            height: size
            opacity: 0.5

            ShapePath {
                strokeColor: "transparent"
                fillGradient: RadialGradient {
                    centerX: glow.size / 2; centerY: glow.size / 2; centerRadius: glow.size / 2
                    focalX: glow.size / 2; focalY: glow.size / 2
                    GradientStop { position: 0.0; color: Qt.hsla(glow.hue, 0.85, 0.55, 0.85) }
                    GradientStop { position: 0.45; color: Qt.hsla(glow.hue, 0.85, 0.45, 0.3) }
                    GradientStop { position: 1.0; color: Qt.hsla(glow.hue, 0.85, 0.4, 0.0) }
                }
                startX: 0; startY: 0
                PathLine { x: glow.size; y: 0 }
                PathLine { x: glow.size; y: glow.size }
                PathLine { x: 0; y: glow.size }
                PathLine { x: 0; y: 0 }
            }
        }
    }

    Repeater {
        model: 3
        delegate: Shape {
            id: ribbon
            required property int index
            anchors.fill: parent
            opacity: 0.42
            readonly property real w: root.width
            readonly property real h: root.height
            readonly property real s: root.t * (0.16 + index * 0.04)
            readonly property real thick: h * (0.06 + 0.035 * Math.sin(s * 0.7 + index))
            readonly property real hue: (root.baseHue + 0.18 + index * 0.16 + root.t * 0.006) % 1
            // height of the ribbon's edge at four points across the screen
            function edge(k) { return h * (0.32 + index * 0.14) + h * 0.15 * Math.sin(s + index * 2.1 + k * 2.4) }

            ShapePath {
                strokeColor: "transparent"
                fillGradient: LinearGradient {
                    x1: 0; y1: 0; x2: ribbon.w; y2: 0
                    GradientStop { position: 0.0; color: Qt.hsla(ribbon.hue, 0.9, 0.62, 0.0) }
                    GradientStop { position: 0.3; color: Qt.hsla(ribbon.hue, 0.9, 0.62, 0.85) }
                    GradientStop { position: 0.7; color: Qt.hsla((ribbon.hue + 0.12) % 1, 0.9, 0.62, 0.85) }
                    GradientStop { position: 1.0; color: Qt.hsla((ribbon.hue + 0.12) % 1, 0.9, 0.62, 0.0) }
                }
                startX: -ribbon.w * 0.05; startY: ribbon.edge(0)
                PathCubic {
                    x: ribbon.w * 1.05; y: ribbon.edge(3)
                    control1X: ribbon.w * 0.33; control1Y: ribbon.edge(1)
                    control2X: ribbon.w * 0.66; control2Y: ribbon.edge(2)
                }
                PathLine { x: ribbon.w * 1.05; y: ribbon.edge(3) + ribbon.thick }
                PathCubic {
                    x: -ribbon.w * 0.05; y: ribbon.edge(0) + ribbon.thick * 0.6
                    control1X: ribbon.w * 0.66; control1Y: ribbon.edge(2) + ribbon.thick * 1.6
                    control2X: ribbon.w * 0.33; control2Y: ribbon.edge(1) + ribbon.thick * 0.8
                }
            }
        }
    }
}
