// SPDX-License-Identifier: MIT
// Chameleon Screen's settings window: Kirigami and Kirigami Addons (FormCard).
// What it shows and changes comes from the C++ side (the "backend" object, SettingsBackend).
import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.kirigamiaddons.formcard as FormCard

Kirigami.ApplicationWindow {
    id: window

    required property var backend

    title: backend.appName
    width: Kirigami.Units.gridUnit * 34
    height: Kirigami.Units.gridUnit * 44
    minimumWidth: Kirigami.Units.gridUnit * 24
    minimumHeight: Kirigami.Units.gridUnit * 28

    // Rounder cards than Kirigami's default, as in the other Chameleon apps
    readonly property real cardRadius: Kirigami.Units.cornerRadius * 2.5
    readonly property bool locksFirst: backend.enabled && backend.lockMinutes > 0 && backend.minutes >= backend.lockMinutes
    property bool closeAnyway: false

    pageStack.globalToolBar.style: Kirigami.ApplicationHeaderStyle.ToolBar
    pageStack.initialPage: page

    // Screen Locking settings may have changed while the window was in the background
    onActiveChanged: if (active) backend.refreshLock()

    onClosing: close => {
        if (backend.dirty && !closeAnyway) {
            close.accepted = false;
            closeDialog.open();
        }
    }

    Connections {
        target: window.backend
        function onNotice(text, kind) {
            banner.text = text;
            banner.type = kind === "positive" ? Kirigami.MessageType.Positive
                        : kind === "error" ? Kirigami.MessageType.Error
                        : kind === "warning" ? Kirigami.MessageType.Warning
                        : Kirigami.MessageType.Information;
            banner.visible = true;
        }
        // Start the preview afresh, so it shows the new choices (Photo Frame rereads its folder)
        function onPreviewChanged() {
            preview.source = "";
            preview.source = window.backend.saverQml;
        }
    }

    FormCard.FormCardPage {
        id: page

        title: window.backend.appName

        actions: [
            Kirigami.Action {
                text: qsTr("Apply")
                icon.name: "dialog-ok-apply"
                tooltip: qsTr("Save the settings and start or stop the screen saver")
                onTriggered: window.backend.apply()
            },
            Kirigami.Action {
                text: qsTr("Preview Full Screen")
                icon.name: "view-fullscreen"
                tooltip: qsTr("Any key, click or mouse movement ends it")
                onTriggered: window.backend.previewFullScreen()
            }
        ]

        header: ColumnLayout {
            spacing: 0

            Kirigami.InlineMessage {
                id: banner
                Layout.fillWidth: true
                position: Kirigami.InlineMessage.Position.Header
                showCloseButton: true
                visible: false
            }

            Kirigami.InlineMessage {
                Layout.fillWidth: true
                position: Kirigami.InlineMessage.Position.Header
                type: Kirigami.MessageType.Warning
                visible: window.locksFirst
                text: qsTr("Plasma locks the screen after %1 minutes, before the screen saver would start. Choose fewer minutes here, or lock later in Screen Locking settings.").arg(window.backend.lockMinutes)
                actions: Kirigami.Action {
                    text: qsTr("Screen Locking Settings…")
                    icon.name: "system-lock-screen"
                    onTriggered: window.backend.openLockSettings()
                }
            }
        }

        // ----- the screen saver and its preview -----
        FormCard.FormHeader {
            title: qsTr("Screen Saver")
        }

        FormCard.FormCard {
            _cornerRadius: cardWidthRestricted ? window.cardRadius : 0

            Item {
                Layout.fillWidth: true
                Layout.preferredHeight: width * 9 / 16
                Layout.margins: Kirigami.Units.largeSpacing

                Rectangle {
                    anchors.fill: parent
                    color: "black"
                    radius: Kirigami.Units.cornerRadius
                }

                Loader {
                    id: preview
                    objectName: "preview"
                    anchors.fill: parent
                    anchors.margins: 1
                    clip: true
                    source: window.backend.saverQml
                }
            }

            FormCard.FormDelegateSeparator {}

            FormCard.FormComboBoxDelegate {
                text: qsTr("Screen saver")
                model: window.backend.savers
                textRole: "name"
                valueRole: "id"
                currentIndex: window.backend.saverIndex
                description: window.backend.saverDescription
                displayMode: FormCard.FormComboBoxDelegate.ComboBox
                onActivated: window.backend.saver = currentValue
            }

            // Photo Frame
            FormCard.FormDelegateSeparator { visible: window.backend.saver === "photos" }

            FormCard.FormTextFieldDelegate {
                id: folderField
                visible: window.backend.saver === "photos"
                label: qsTr("Pictures from")
                text: window.backend.photoFolder
                onEditingFinished: window.backend.photoFolder = text
            }

            FormCard.FormButtonDelegate {
                visible: window.backend.saver === "photos"
                icon.name: "document-open-folder"
                text: qsTr("Choose Folder…")
                onClicked: window.backend.chooseFolder()
            }

            // Message
            FormCard.FormDelegateSeparator { visible: window.backend.saver === "message" }

            FormCard.FormTextFieldDelegate {
                visible: window.backend.saver === "message"
                label: qsTr("Text")
                text: window.backend.message
                placeholderText: "Chameleon"
                maximumLength: window.backend.maxMessageLength
                onEditingFinished: window.backend.message = text
            }

            Repeater {
                model: [
                    { key: "background", title: qsTr("Background colour") },
                    { key: "text", title: qsTr("Text colour") }
                ]

                delegate: ColumnLayout {
                    id: colorItem
                    required property var modelData
                    Layout.fillWidth: true
                    spacing: 0
                    visible: window.backend.saver === "message"

                    FormCard.FormDelegateSeparator {}

                    FormCard.AbstractFormDelegate {
                        Layout.fillWidth: true
                        onClicked: window.backend.chooseColor(colorItem.modelData.key)
                        Accessible.name: colorItem.modelData.title

                        contentItem: RowLayout {
                            spacing: Kirigami.Units.largeSpacing

                            Kirigami.Icon {
                                source: "color-management"
                                Layout.preferredWidth: Kirigami.Units.iconSizes.small
                                Layout.preferredHeight: Kirigami.Units.iconSizes.small
                            }
                            Controls.Label {
                                Layout.fillWidth: true
                                text: colorItem.modelData.title
                            }
                            Rectangle {
                                Layout.preferredWidth: Kirigami.Units.gridUnit * 2
                                Layout.preferredHeight: Kirigami.Units.gridUnit
                                radius: Kirigami.Units.cornerRadius
                                color: colorItem.modelData.key === "background" ? window.backend.backgroundColor
                                                                                : window.backend.textColor
                                border.color: Kirigami.ColorUtils.linearInterpolation(Kirigami.Theme.backgroundColor, Kirigami.Theme.textColor, 0.3)
                            }
                        }
                    }
                }
            }

            // Gecko
            FormCard.FormDelegateSeparator { visible: window.backend.saver === "gecko" }

            FormCard.FormComboBoxDelegate {
                visible: window.backend.saver === "gecko"
                text: qsTr("Gecko size")
                model: window.backend.geckoSizes
                currentIndex: window.backend.geckoIndex
                displayMode: FormCard.FormComboBoxDelegate.ComboBox
                onActivated: index => window.backend.geckoIndex = index
            }
        }

        // ----- when it starts -----
        FormCard.FormHeader {
            title: qsTr("When It Starts")
        }

        FormCard.FormCard {
            _cornerRadius: cardWidthRestricted ? window.cardRadius : 0

            FormCard.FormSwitchDelegate {
                text: qsTr("Start the screen saver")
                description: qsTr("Also after every login")
                checked: window.backend.enabled
                onToggled: window.backend.enabled = checked
            }

            FormCard.FormDelegateSeparator {}

            FormCard.FormSpinBoxDelegate {
                label: qsTr("Minutes without keyboard or mouse use")
                enabled: window.backend.enabled
                from: window.backend.minMinutes
                to: window.backend.maxMinutes
                value: window.backend.minutes
                onValueChanged: if (value !== window.backend.minutes) window.backend.minutes = value
            }

            FormCard.FormDelegateSeparator {}

            FormCard.FormButtonDelegate {
                icon.name: "system-lock-screen"
                text: qsTr("Screen Locking Settings…")
                description: window.backend.lockMinutes > 0 ? qsTr("Plasma locks the screen after %1 minutes").arg(window.backend.lockMinutes)
                                                            : qsTr("Plasma doesn't lock the screen by itself")
                onClicked: window.backend.openLockSettings()
            }
        }

        FormCard.FormSectionText {
            text: qsTr("It doesn't start while something keeps the screen on, such as a video playing in a browser, and it closes when the screen locks. Plasma's own lock screen and screen turn-off still happen at the times set in System Settings.")
        }

        FormCard.FormCard {
            _cornerRadius: cardWidthRestricted ? window.cardRadius : 0
            Layout.topMargin: Kirigami.Units.largeSpacing

            FormCard.FormButtonDelegate {
                icon.name: "dialog-ok-apply"
                text: qsTr("Apply")
                description: window.backend.dirty ? qsTr("You have changes that aren't saved yet")
                                                  : qsTr("Save the settings and start or stop the screen saver")
                onClicked: window.backend.apply()
            }
        }

        FormCard.FormSectionText {
            text: window.backend.appName + " " + window.backend.version + " · " + qsTr("part of Chameleon Tweaks")
        }
    }

    Kirigami.PromptDialog {
        id: closeDialog
        objectName: "closeDialog"

        title: qsTr("Apply your changes?")
        subtitle: qsTr("Some screen saver settings have changed and aren't saved yet.")
        standardButtons: Kirigami.Dialog.Cancel
        customFooterActions: [
            Kirigami.Action {
                text: qsTr("Apply")
                icon.name: "dialog-ok-apply"
                onTriggered: {
                    closeDialog.close();
                    if (window.backend.apply()) {
                        window.closeAnyway = true;
                        window.close();
                    }
                }
            },
            Kirigami.Action {
                text: qsTr("Discard")
                icon.name: "edit-delete-remove"
                onTriggered: {
                    closeDialog.close();
                    window.closeAnyway = true;
                    window.close();
                }
            }
        ]
    }
}
