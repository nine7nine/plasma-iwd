/*
 *  plasma-iwd — root plasmoid item.
 *  Copyright 2026 and contributors — GPL-3.0-or-later
 */

import QtQuick
import QtQuick.Layouts

import org.kde.plasma.plasmoid
import org.kde.plasma.core as PlasmaCore
import org.kde.kirigami as Kirigami

import io.github.iwd.backend

PlasmoidItem {
    id: root

    // ---- backend ------------------------------------------------------------
    IwdManager {
        id: backend
    }

    Binding {
        target: backend
        property: "showHiddenNetworks"
        value: Plasmoid.configuration.showHiddenNetworks
    }

    // The auth agent fires this when iwd needs a credential. We surface it as a
    // pending request the popup renders, and pop the widget open so the user
    // notices. Kept on root so it survives the popup being collapsed.
    property var pendingSecret: null

    Connections {
        target: backend
        function onSecretRequested(id, ssid, networkPath, kind, knownUser) {
            root.pendingSecret = {
                "id": id, "ssid": ssid, "path": networkPath,
                "kind": kind, "user": knownUser
            };
            root.expanded = true;
        }
        function onSecretCanceled(id) {
            if (root.pendingSecret && root.pendingSecret.id === id) {
                root.pendingSecret = null;
            }
        }
        function onNotification(text, error) {
            root.lastMessage = text;
            root.lastMessageIsError = error;
            root.messageStamp = Date.now();
        }
    }

    property string lastMessage: ""
    property bool lastMessageIsError: false
    property double messageStamp: 0

    // ---- derived state ------------------------------------------------------
    // Primary device: prefer one that is currently a station, else the first.
    readonly property var primaryDevice: {
        const list = backend.devices;
        for (let i = 0; i < list.length; ++i) {
            if (list[i].station) {
                return list[i];
            }
        }
        return list.length > 0 ? list[0] : null;
    }
    readonly property var station: primaryDevice ? primaryDevice.station : null
    readonly property var accessPoint: primaryDevice ? primaryDevice.accessPoint : null

    readonly property int signalLevel: station ? station.signalLevel : -1

    function clearSecret() {
        root.pendingSecret = null;
    }

    // ---- icon / tooltip -----------------------------------------------------
    readonly property string statusIcon: {
        if (!backend.available || !primaryDevice) {
            return "network-wireless-disconnected";
        }
        if (!primaryDevice.adapterPowered) {
            return "network-wireless-hardware-disabled-symbolic";
        }
        if (!primaryDevice.powered) {
            return "network-wireless-disabled-symbolic";
        }
        if (accessPoint) {
            return "network-wireless-hotspot";
        }
        if (!station) {
            return "network-wireless-disconnected";
        }
        if (station.connected || station.connecting) {
            const names = ["network-wireless-signal-excellent-symbolic",
                           "network-wireless-signal-good-symbolic",
                           "network-wireless-signal-ok-symbolic",
                           "network-wireless-signal-weak-symbolic",
                           "network-wireless-signal-none-symbolic"];
            const lvl = (signalLevel >= 0 && signalLevel <= 4) ? signalLevel : 1;
            return names[lvl];
        }
        return "network-wireless-disconnected";
    }

    Plasmoid.icon: statusIcon

    toolTipMainText: {
        if (!backend.available) {
            return i18n("iwd is not running");
        }
        if (!primaryDevice) {
            return i18n("No wireless device");
        }
        if (accessPoint) {
            return accessPoint.started ? i18n("Access point active") : i18n("Access point mode");
        }
        if (station && station.connected) {
            return i18n("Connected to %1", station.connectedNetworkName);
        }
        if (station && station.connecting) {
            return i18n("Connecting to %1", station.connectedNetworkName);
        }
        return i18n("Not connected");
    }

    toolTipSubText: {
        if (!backend.available || !primaryDevice) {
            return "";
        }
        if (!primaryDevice.adapterPowered) {
            return i18n("Wireless hardware is disabled");
        }
        if (!primaryDevice.powered) {
            return i18n("Wireless interface is disabled");
        }
        return primaryDevice.name;
    }

    Plasmoid.status: {
        if (station && (station.connected || station.connecting)) {
            return PlasmaCore.Types.ActiveStatus;
        }
        if (accessPoint && accessPoint.started) {
            return PlasmaCore.Types.ActiveStatus;
        }
        return PlasmaCore.Types.PassiveStatus;
    }

    // Trigger a fresh scan whenever the popup is opened.
    onExpandedChanged: {
        if (!root.expanded) {
            return;
        }
        if (primaryDevice) {
            primaryDevice.refreshNetworkManagerState();
        }
        if (station && Plasmoid.configuration.scanOnOpen && !station.scanning) {
            station.scan();
        }
    }

    // ---- representations ----------------------------------------------------
    compactRepresentation: CompactRepresentation {
        rootItem: root
    }

    fullRepresentation: FullRepresentation {
        rootItem: root
        manager: backend
    }

    Plasmoid.contextualActions: [
        PlasmaCore.Action {
            text: i18n("Refresh")
            icon.name: "view-refresh"
            enabled: root.station !== null && !(root.station && root.station.scanning)
            onTriggered: if (root.station) root.station.scan()
        }
    ]
}
