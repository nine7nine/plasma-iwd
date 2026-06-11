/*
 *  plasma-iwd — Wi-Fi Easy Connect (DPP) view.
 *  Copyright 2026 and contributors — GPL-3.0-or-later
 *
 *  Both roles surface a provisioning URI rendered as a QR code:
 *    configurator — share the currently connected network; an enrollee
 *                   (phone, IoT device) scans the code to join.
 *    enrollee     — this machine wants credentials; a configurator
 *                   (router, phone) scans the code to onboard it.
 */

import QtQuick
import QtQuick.Layouts

import org.kde.plasma.components as PlasmaComponents
import org.kde.plasma.extras as PlasmaExtras
import org.kde.kirigami as Kirigami
import org.kde.prison as Prison

PlasmaComponents.ScrollView {
    id: scroll

    property var device
    property var station
    property var dpp

    readonly property bool running: dpp && dpp.started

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

            // DPP interface absent — adapter is not in station mode or iwd
            // lacks Easy Connect support.
            PlasmaExtras.PlaceholderMessage {
                Layout.fillWidth: true
                Layout.topMargin: Kirigami.Units.gridUnit
                visible: !scroll.dpp
                iconName: "view-barcode-qr"
                text: i18n("Easy Connect is not available")
                explanation: i18n("Wi-Fi Easy Connect requires the adapter to be in station mode and a version of iwd with device provisioning support.")
            }

            // Idle — offer the two roles.
            ColumnLayout {
                Layout.fillWidth: true
                visible: scroll.dpp && !scroll.running
                spacing: Kirigami.Units.largeSpacing

                Kirigami.Heading {
                    level: 3
                    text: i18n("Wi-Fi Easy Connect")
                }
                PlasmaComponents.Label {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: i18n("Share your current network with another device, or receive credentials from a device that is already connected — no password typing needed.")
                }

                PlasmaComponents.Button {
                    Layout.fillWidth: true
                    text: i18n("Share this network")
                    icon.name: "document-share"
                    enabled: scroll.station && scroll.station.connected
                    onClicked: scroll.dpp.startConfigurator()
                }
                PlasmaComponents.Label {
                    Layout.fillWidth: true
                    visible: !(scroll.station && scroll.station.connected)
                    wrapMode: Text.WordWrap
                    font: Kirigami.Theme.smallFont
                    opacity: 0.7
                    text: i18n("Connect to a network first to share it.")
                }

                PlasmaComponents.Button {
                    Layout.fillWidth: true
                    text: i18n("Join a network")
                    icon.name: "network-connect"
                    onClicked: scroll.dpp.startEnrollee()
                }
            }

            // Active session — show the QR code.
            ColumnLayout {
                Layout.fillWidth: true
                visible: scroll.running
                spacing: Kirigami.Units.largeSpacing

                Kirigami.Heading {
                    level: 3
                    text: scroll.dpp && scroll.dpp.role === "configurator"
                          ? i18n("Sharing %1", scroll.station && scroll.station.connectedNetworkName.length > 0
                                               ? scroll.station.connectedNetworkName : i18n("this network"))
                          : i18n("Waiting to be configured")
                }
                PlasmaComponents.Label {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: scroll.dpp && scroll.dpp.role === "configurator"
                          ? i18n("Scan this code with the device you want to connect.")
                          : i18n("Scan this code from a device that is already on the network you want to join.")
                }

                // QR code on a white tile so it scans reliably on dark themes.
                Rectangle {
                    Layout.alignment: Qt.AlignHCenter
                    color: "white"
                    radius: Kirigami.Units.smallSpacing
                    implicitWidth: barcode.implicitWidth + Kirigami.Units.largeSpacing * 2
                    implicitHeight: barcode.implicitHeight + Kirigami.Units.largeSpacing * 2
                    visible: scroll.dpp && scroll.dpp.uri.length > 0

                    Prison.Barcode {
                        id: barcode
                        anchors.centerIn: parent
                        barcodeType: Prison.Barcode.QRCode
                        content: scroll.dpp ? scroll.dpp.uri : ""
                        implicitWidth: Kirigami.Units.gridUnit * 10
                        implicitHeight: Kirigami.Units.gridUnit * 10
                    }
                }

                PlasmaComponents.BusyIndicator {
                    Layout.alignment: Qt.AlignHCenter
                    visible: !scroll.dpp || scroll.dpp.uri.length === 0
                    running: visible
                }

                PlasmaComponents.Button {
                    Layout.alignment: Qt.AlignHCenter
                    text: i18n("Stop")
                    icon.name: "media-playback-stop"
                    onClicked: scroll.dpp.stop()
                }
            }
        }
    }
}
