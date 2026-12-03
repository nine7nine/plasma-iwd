/*
 *  plasma-iwd — compact (panel) representation: the tray icon.
 *  Copyright 2026 and contributors — GPL-3.0-or-later
 */

import QtQuick

import org.kde.plasma.plasmoid
import org.kde.kirigami as Kirigami

MouseArea {
    id: compactRoot

    property var rootItem

    acceptedButtons: Qt.LeftButton | Qt.MiddleButton
    hoverEnabled: true

    onClicked: (mouse) => {
        if (mouse.button === Qt.MiddleButton && rootItem.station) {
            // Middle-click toggles the wireless interface power.
            if (rootItem.primaryDevice) {
                rootItem.primaryDevice.setPowered(!rootItem.primaryDevice.powered);
            }
        } else {
            rootItem.expanded = !rootItem.expanded;
        }
    }

    Kirigami.Icon {
        id: icon
        anchors.fill: parent
        source: rootItem ? rootItem.statusIcon : "network-wireless-disconnected"
        active: compactRoot.containsMouse
    }

    // A subtle spinner overlay while a scan is in flight.
    Kirigami.Icon {
        anchors {
            right: parent.right
            bottom: parent.bottom
        }
        width: Math.round(parent.width / 2)
        height: width
        source: "view-refresh-symbolic"
        visible: rootItem && rootItem.station && rootItem.station.scanning
        RotationAnimator on rotation {
            running: !!(rootItem && rootItem.station && rootItem.station.scanning)
            from: 0; to: 360
            duration: 1200
            loops: Animation.Infinite
        }
    }
}
