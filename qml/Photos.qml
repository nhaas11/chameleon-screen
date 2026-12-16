// SPDX-License-Identifier: MIT
// Photo Frame: pictures from a folder in random order, each zooming in slowly and cross-fading to the next.
import QtQuick
import Qt.labs.folderlistmodel

Rectangle {
    id: root
    color: "black"

    property int shown: -1
    property Item front: null

    FolderListModel {
        id: pictures
        folder: photoFolder
        showDirs: false
        caseSensitive: false
        nameFilters: ["*.jpg", "*.jpeg", "*.png", "*.webp", "*.avif", "*.heic"]
    }

    function next() {
        if (pictures.count === 0)
            return
        let i = Math.floor(Math.random() * pictures.count)
        if (pictures.count > 1 && i === shown)
            i = (i + 1) % pictures.count
        shown = i
        const slide = front === slideA ? slideB : slideA
        slide.source = pictures.get(i, "fileUrl")
    }

    Timer {
        interval: 9000; repeat: true; triggeredOnStart: true
        running: pictures.status === FolderListModel.Ready && pictures.count > 0
        onTriggered: root.next()
    }

    component Slide: Image {
        id: slide
        anchors.fill: parent
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        cache: false
        sourceSize: Qt.size(Math.max(root.width, 64), Math.max(root.height, 64))
        opacity: 0
        transformOrigin: Item.Center
        onStatusChanged: {
            if (status !== Image.Ready)
                return
            const behind = root.front
            root.front = slide
            slide.z = 2
            if (behind) behind.z = 1
            const corners = [Item.TopLeft, Item.TopRight, Item.BottomLeft, Item.BottomRight, Item.Center]
            slide.transformOrigin = corners[Math.floor(Math.random() * corners.length)]
            zoom.restart()
            fadeIn.restart()
        }
        NumberAnimation on opacity { id: fadeIn; running: false; from: 0; to: 1; duration: 1600; easing.type: Easing.InOutQuad }
        NumberAnimation on scale { id: zoom; running: false; from: 1.0; to: 1.12; duration: 11000 }
    }

    Slide { id: slideA }
    Slide { id: slideB }

    Text {
        anchors.centerIn: parent
        width: parent.width * 0.8
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
        visible: pictures.status === FolderListModel.Ready && pictures.count === 0
        text: "No pictures in " + decodeURIComponent(String(photoFolder).replace("file://", ""))
        color: "#9aa4b2"
        font.pixelSize: Math.max(12, root.height * 0.035)
    }
}
