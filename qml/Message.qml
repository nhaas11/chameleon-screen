// SPDX-License-Identifier: MIT
// Message: your own text glides across the screen, at a new height on every pass, on your background colour.
import QtQuick

Rectangle {
    id: root
    color: backgroundColor

    Text {
        id: message
        text: messageText
        color: textColor
        font.pixelSize: Math.max(12, root.height * 0.14)
        font.weight: Font.DemiBold
        y: (root.height - height) / 2
        x: root.width
    }

    NumberAnimation {
        id: glide
        target: message
        property: "x"
        // speed in screen heights per second, so it looks the same on every monitor and in the preview
        onFinished: root.pass()
    }

    function pass() {
        if (root.width <= 0 || root.height <= 0)
            return
        const room = Math.max(0, root.height - message.height)
        message.y = room * (0.08 + 0.84 * Math.random())
        glide.from = root.width
        glide.to = -message.width
        glide.duration = 1000 * (root.width + message.width) / (root.height * 0.22)
        glide.restart()
    }

    onWidthChanged: pass()
    onHeightChanged: pass()
    Component.onCompleted: pass()
}
