/*
 *  plasma-iwd — Wi-Fi hotspot (AP mode) control.
 *  Copyright 2026 and contributors — GPL-3.0-or-later
 */

import QtQuick
import QtQuick.Layouts

import org.kde.plasma.components as PlasmaComponents
import org.kde.plasma.extras as PlasmaExtras
import org.kde.kirigami as Kirigami

PlasmaComponents.ScrollView {
    id: scroll

    property var device
    property var accessPoint

    readonly property bool isApMode: device && device.mode === "ap"
    readonly property bool running: accessPoint && accessPoint.started

    contentItem: Flickable {
        id: flick
        contentWidth: width
        contentHeight: col.implicitHeight + Kirigami.Units.largeSpacing * 2
        clip: true

        ColumnLayout {
            id: col
            x: Kirigami.Units.largeSpacing
            y: Kirigami.Units.largeSpacing
            width: flick.width - Kirigami.Units.largeSpacing * 2
            spacing: Kirigami.Units.largeSpacing

            // Not in AP mode yet — offer to switch.
            PlasmaExtras.PlaceholderMessage {
                Layout.fillWidth: true
                Layout.topMargin: Kirigami.Units.gridUnit
                visible: !scroll.isApMode
                iconName: "network-wireless-hotspot"
                text: i18n("Share this connection")
                explanation: i18n("Switch the adapter to access-point mode to host a Wi-Fi hotspot. This disconnects any current Wi-Fi connection.")
                helpfulAction: Kirigami.Action {
                    text: i18n("Switch to hotspot mode")
                    icon.name: "network-wireless-hotspot"
                    enabled: scroll.device !== null
                    onTriggered: scroll.device.setMode("ap")
                }
            }

            // Running hotspot summary.
            ColumnLayout {
                Layout.fillWidth: true
                visible: scroll.isApMode && scroll.running
                spacing: Kirigami.Units.smallSpacing

                Kirigami.Heading {
                    level: 3
                    text: i18n("Hotspot is active")
                }
                PlasmaComponents.Label {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: i18n("Network name: %1", accessPoint && accessPoint.name.length > 0
                                                     ? accessPoint.name : i18n("(unknown)"))
                }
                PlasmaComponents.Button {
                    text: i18n("Stop hotspot")
                    icon.name: "media-playback-stop"
                    onClicked: accessPoint.stop()
                }
            }

            // Configuration form to start a hotspot.
            Kirigami.FormLayout {
                Layout.fillWidth: true
                visible: scroll.isApMode && !scroll.running

                PlasmaComponents.TextField {
                    id: ssidField
                    Kirigami.FormData.label: i18n("Network name:")
                    placeholderText: i18n("Hotspot SSID")
                }
                PlasmaComponents.TextField {
                    id: pskField
                    Kirigami.FormData.label: i18n("Password:")
                    echoMode: TextInput.Password
                    placeholderText: i18n("At least 8 characters")
                }
                RowLayout {
                    PlasmaComponents.Button {
                        text: i18n("Start hotspot")
                        icon.name: "media-playback-start"
                        enabled: ssidField.text.length > 0 && pskField.text.length >= 8
                        onClicked: scroll.accessPoint.start(ssidField.text, pskField.text)
                    }
                    PlasmaComponents.Button {
                        text: i18n("Back to Wi-Fi")
                        icon.name: "network-wireless"
                        onClicked: scroll.device.setMode("station")
                    }
                }
            }
        }
    }
}
