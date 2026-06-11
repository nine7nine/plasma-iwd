/*
 *  plasma-iwd — inline credential prompt driven by the iwd auth agent.
 *  Copyright 2026 and contributors — GPL-3.0-or-later
 *
 *  kind: 0 Passphrase, 1 PrivateKey, 2 UserAndPassword, 3 Password (user known)
 */

import QtQuick
import QtQuick.Layouts

import org.kde.plasma.components as PlasmaComponents
import org.kde.kirigami as Kirigami

Rectangle {
    id: panel

    property var request
    signal submitted(var id, string secret, string password)
    signal cancelled(var id)

    readonly property int kind: request ? request.kind : 0
    readonly property bool needsUser: kind === 2
    readonly property bool userKnown: kind === 3

    implicitHeight: visible ? layout.implicitHeight + Kirigami.Units.largeSpacing * 2 : 0
    radius: Kirigami.Units.cornerRadius
    color: Kirigami.Theme.backgroundColor
    border.color: Kirigami.Theme.focusColor
    border.width: 1

    Kirigami.Theme.colorSet: Kirigami.Theme.View

    onRequestChanged: {
        passwordField.text = "";
        userField.text = request && request.user ? request.user : "";
        if (request) {
            const target = needsUser ? userField : passwordField;
            Qt.callLater(() => target.forceActiveFocus());
        }
    }

    ColumnLayout {
        id: layout
        anchors.fill: parent
        anchors.margins: Kirigami.Units.largeSpacing
        spacing: Kirigami.Units.smallSpacing

        RowLayout {
            Layout.fillWidth: true
            Kirigami.Icon {
                source: "network-wireless-secure-signal"
                implicitWidth: Kirigami.Units.iconSizes.smallMedium
                implicitHeight: Kirigami.Units.iconSizes.smallMedium
            }
            Kirigami.Heading {
                Layout.fillWidth: true
                level: 4
                elide: Text.ElideRight
                text: {
                    const name = (request && request.ssid && request.ssid.length > 0)
                                 ? request.ssid : i18n("the network");
                    if (panel.kind === 1) return i18n("Private key password for %1", name);
                    return i18n("Authenticate to %1", name);
                }
            }
        }

        PlasmaComponents.TextField {
            id: userField
            Layout.fillWidth: true
            visible: panel.needsUser || panel.userKnown
            enabled: panel.needsUser
            placeholderText: i18n("Username")
            onAccepted: passwordField.forceActiveFocus()
        }

        PlasmaComponents.TextField {
            id: passwordField
            Layout.fillWidth: true
            echoMode: revealAction.checked ? TextInput.Normal : TextInput.Password
            placeholderText: panel.kind === 1 ? i18n("Key password") : i18n("Password")
            onAccepted: panel.accept()

            // A reveal toggle pinned inside the field.
            PlasmaComponents.ToolButton {
                id: revealAction
                checkable: true
                icon.name: revealAction.checked ? "visibility" : "hint"
                anchors {
                    right: parent.right
                    verticalCenter: parent.verticalCenter
                    rightMargin: Kirigami.Units.smallSpacing
                }
                flat: true
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Item { Layout.fillWidth: true }
            PlasmaComponents.Button {
                text: i18n("Cancel")
                icon.name: "dialog-cancel"
                onClicked: panel.cancelled(panel.request.id)
            }
            PlasmaComponents.Button {
                text: i18n("Connect")
                icon.name: "network-connect"
                enabled: passwordField.text.length > 0 && (!panel.needsUser || userField.text.length > 0)
                onClicked: panel.accept()
            }
        }
    }

    function accept() {
        if (!request) {
            return;
        }
        if (needsUser) {
            panel.submitted(request.id, userField.text, passwordField.text);
        } else {
            panel.submitted(request.id, passwordField.text, "");
        }
    }
}
