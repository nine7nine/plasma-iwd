/*
 *  plasma-iwd — inline prompt for a hidden network SSID.
 *  Copyright 2026 and contributors — GPL-3.0-or-later
 *
 *  Rendered inline at the top of the popup rather than as an OverlaySheet:
 *  overlay sheets steal focus and can dismiss the whole plasmoid popup.
 */

import QtQuick
import QtQuick.Layouts

import org.kde.plasma.components as PlasmaComponents
import org.kde.kirigami as Kirigami

Rectangle {
    id: panel

    property var station
    signal done()

    implicitHeight: visible ? layout.implicitHeight + Kirigami.Units.largeSpacing * 2 : 0
    radius: Kirigami.Units.cornerRadius
    color: Kirigami.Theme.backgroundColor
    border.color: Kirigami.Theme.focusColor
    border.width: 1
    Kirigami.Theme.colorSet: Kirigami.Theme.View

    onVisibleChanged: {
        if (visible) {
            ssidField.text = "";
            Qt.callLater(() => ssidField.forceActiveFocus());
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
                source: "view-hidden"
                implicitWidth: Kirigami.Units.iconSizes.smallMedium
                implicitHeight: Kirigami.Units.iconSizes.smallMedium
            }
            Kirigami.Heading {
                Layout.fillWidth: true
                level: 4
                text: i18n("Connect to a hidden network")
            }
        }

        PlasmaComponents.TextField {
            id: ssidField
            Layout.fillWidth: true
            placeholderText: i18n("Network name (SSID)")
            onAccepted: panel.accept()
        }

        RowLayout {
            Layout.fillWidth: true
            Item { Layout.fillWidth: true }
            PlasmaComponents.Button {
                text: i18n("Cancel")
                icon.name: "dialog-cancel"
                onClicked: panel.done()
            }
            PlasmaComponents.Button {
                text: i18n("Connect")
                icon.name: "network-connect"
                enabled: ssidField.text.length > 0
                onClicked: panel.accept()
            }
        }
    }

    function accept() {
        if (station && ssidField.text.length > 0) {
            station.connectHidden(ssidField.text);
        }
        panel.done();
    }
}
