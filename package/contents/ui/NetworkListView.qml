/*
 *  plasma-iwd — list of visible networks for the active station.
 *  Copyright 2026 and contributors — GPL-3.0-or-later
 */

import QtQuick
import QtQuick.Layouts

import org.kde.plasma.components as PlasmaComponents
import org.kde.plasma.extras as PlasmaExtras
import org.kde.kirigami as Kirigami

PlasmaComponents.ScrollView {
    id: scroll

    property var station
    property var device

    contentItem: ListView {
        id: list
        model: station ? station.networks : null
        clip: true
        currentIndex: -1
        reuseItems: true

        PlasmaExtras.PlaceholderMessage {
            anchors.centerIn: parent
            width: parent.width - Kirigami.Units.gridUnit * 4
            visible: list.count === 0
            iconName: "network-wireless"
            text: (station && station.scanning) ? i18n("Scanning…") : i18n("No networks found")
        }

        delegate: PlasmaComponents.ItemDelegate {
            id: row
            width: ListView.view.width
            enabled: !model.hidden
            highlighted: model.connected

            onClicked: {
                // Ignore clicks while an attempt is in flight: interrupting a
                // half-finished connect (a double-click, or picking another
                // network mid-switch) can wedge iwd until it is restarted.
                if (model.hidden || !station || station.busy) {
                    return;
                }
                if (model.connected) {
                    station.disconnectStation();
                } else {
                    station.connectNetwork(model.path);
                }
            }

            contentItem: RowLayout {
                spacing: Kirigami.Units.smallSpacing

                // Signal icon + security overlay.
                Item {
                    Layout.preferredWidth: Kirigami.Units.iconSizes.medium
                    Layout.preferredHeight: Kirigami.Units.iconSizes.medium

                    Kirigami.Icon {
                        anchors.fill: parent
                        source: {
                            const names = ["network-wireless-signal-excellent",
                                           "network-wireless-signal-good",
                                           "network-wireless-signal-ok",
                                           "network-wireless-signal-weak",
                                           "network-wireless-signal-none"];
                            const lvl = (model.signalLevel >= 0 && model.signalLevel <= 4)
                                        ? model.signalLevel : 4;
                            return names[lvl];
                        }
                    }
                    Kirigami.Icon {
                        width: Kirigami.Units.iconSizes.small
                        height: width
                        anchors { right: parent.right; bottom: parent.bottom }
                        source: "object-locked-symbolic"
                        visible: model.secured
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 0

                    PlasmaComponents.Label {
                        Layout.fillWidth: true
                        text: model.name
                        elide: Text.ElideRight
                        font.weight: model.connected ? Font.Bold : Font.Normal
                    }
                    PlasmaExtras.DescriptiveLabel {
                        Layout.fillWidth: true
                        elide: Text.ElideRight
                        font: Kirigami.Theme.smallFont
                        visible: text.length > 0
                        text: {
                            if (model.connected) return i18n("Connected");
                            if (model.connecting) return i18n("Connecting…");
                            if (model.hidden) return i18n("Hidden access point");
                            if (model.known) return i18n("Known");
                            return securityLabel(model.securityType);
                        }
                    }
                }

                PlasmaComponents.BusyIndicator {
                    visible: model.connecting
                    running: visible
                    implicitWidth: Kirigami.Units.iconSizes.small
                    implicitHeight: Kirigami.Units.iconSizes.small
                }

                Kirigami.Icon {
                    visible: model.connected
                    source: "emblem-success"
                    implicitWidth: Kirigami.Units.iconSizes.small
                    implicitHeight: Kirigami.Units.iconSizes.small
                }
            }
        }
    }

    function securityLabel(type) {
        switch (type) {
        case "open": return i18n("Open");
        case "psk": return i18n("WPA/WPA2");
        case "8021x": return i18n("Enterprise (802.1x)");
        case "wep": return i18n("WEP");
        default: return type;
        }
    }
}
