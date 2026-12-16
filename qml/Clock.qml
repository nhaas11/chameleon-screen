// SPDX-License-Identifier: MIT
// Drifting Clock: the time and date glide slowly and bounce off the edges, so no pixel shows the same thing for long.
import QtQuick

Rectangle {
    id: root
    color: "black"

    property date now: new Date()
    property real hue: 0.47
    NumberAnimation on hue { from: 0.47; to: 1.47; duration: 300000; loops: Animation.Infinite }

    Timer {
        interval: 1000; running: true; repeat: true; triggeredOnStart: true
        onTriggered: root.now = new Date()
    }

    Column {
        id: face
        property real vx: 1          // direction; the speed follows the screen size
        property real vy: 1
        spacing: root.height * 0.01

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: Qt.formatTime(root.now, Qt.locale().timeFormat(Locale.ShortFormat))
            font.pixelSize: Math.max(12, root.height * 0.17)
            font.weight: Font.Light
            color: Qt.hsla(root.hue % 1, 0.55, 0.72, 1)
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: root.now.toLocaleDateString(Qt.locale(), Locale.LongFormat)
            font.pixelSize: Math.max(8, root.height * 0.04)
            color: Qt.hsla(root.hue % 1, 0.35, 0.6, 0.9)
        }
    }

    FrameAnimation {
        running: true
        onTriggered: {
            const speed = root.height * 0.03            // screen heights per second / 33
            face.x += face.vx * speed * frameTime
            face.y += face.vy * speed * 0.75 * frameTime
            if (face.x < 0) { face.x = 0; face.vx = 1 }
            if (face.x + face.width > root.width) { face.x = Math.max(0, root.width - face.width); face.vx = -1 }
            if (face.y < 0) { face.y = 0; face.vy = 1 }
            if (face.y + face.height > root.height) { face.y = Math.max(0, root.height - face.height); face.vy = -1 }
        }
    }

    onWidthChanged: face.x = Math.max(0, (width - face.width) / 2)
    onHeightChanged: face.y = Math.max(0, (height - face.height) / 2)
}
