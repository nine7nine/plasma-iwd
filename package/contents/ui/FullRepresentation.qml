/*
 *  plasma-iwd — full (popup) representation.
 *  Copyright 2026 and contributors — GPL-3.0-or-later
 */

import QtQuick
import QtQuick.Layouts

import org.kde.plasma.plasmoid
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.components as PlasmaComponents
import org.kde.plasma.extras as PlasmaExtras
import org.kde.kirigami as Kirigami

PlasmaComponents.Page {
    id: full

    property var rootItem
    property var manager

    readonly property var station: rootItem ? rootItem.station : null
    readonly property var device: rootItem ? rootItem.primaryDevice : null
    readonly property var accessPoint: rootItem ? rootItem.accessPoint : null
    readonly property var dpp: device ? device.dpp : null

    // "networks" | "known" | "hotspot" | "details" | "easyconnect"
    property string currentView: "networks"
    property bool hiddenEntryActive: false

    Layout.minimumWidth: Kirigami.Units.gridUnit * 18
    Layout.minimumHeight: Kirigami.Units.gridUnit * 22
    Layout.preferredWidth: Kirigami.Units.gridUnit * 21
    Layout.preferredHeight: Kirigami.Units.gridUnit * 26

    // ---- header -------------------------------------------------------------
    header: PlasmaExtras.PlasmoidHeading {
        contentItem: RowLayout {
            spacing: Kirigami.Units.smallSpacing

            PlasmaComponents.ToolButton {
                visible: full.currentView !== "networks"
                icon.name: "draw-arrow-back"
                onClicked: full.currentView = "networks"
                PlasmaComponents.ToolTip { text: i18n("Back") }
            }

            Kirigami.Heading {
                Layout.fillWidth: true
                level: 1
                text: {
                    switch (full.currentView) {
                    case "known": return i18n("Known Networks");
                    case "hotspot": return i18n("Wi-Fi Hotspot");
                    case "details": return i18n("Device Details");
                    case "easyconnect": return i18n("Easy Connect");
                    default: return i18n("Wi-Fi");
                    }
                }
                elide: Text.ElideRight
            }

            PlasmaComponents.BusyIndicator {
                visible: full.station && full.station.scanning
                running: visible
                implicitWidth: Kirigami.Units.iconSizes.smallMedium
                implicitHeight: Kirigami.Units.iconSizes.smallMedium
            }

            PlasmaComponents.ToolButton {
                visible: full.currentView === "networks" && full.station
                enabled: full.station && !full.station.scanning
                icon.name: "view-refresh"
                onClicked: full.station.scan()
                PlasmaComponents.ToolTip { text: i18n("Scan for networks") }
            }

            PlasmaComponents.Switch {
                id: powerSwitch
                visible: full.device !== null && full.currentView === "networks"
                checked: full.device && full.device.powered && full.device.adapterPowered
                onToggled: {
                    if (!full.device) {
                        return;
                    }
                    if (!full.device.adapterPowered) {
                        full.device.setAdapterPowered(checked);
                    }
                    full.device.setPowered(checked);
                }
                PlasmaComponents.ToolTip { text: i18n("Enable Wi-Fi") }
            }
        }
    }

    // ---- body ---------------------------------------------------------------
    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // Credential request from the auth agent.
        CredentialPanel {
            Layout.fillWidth: true
            Layout.margins: Kirigami.Units.smallSpacing
            visible: rootItem && rootItem.pendingSecret !== null
            request: rootItem ? rootItem.pendingSecret : null
            onSubmitted: (id, secret, password) => {
                manager.submitSecret(id, secret, password);
                rootItem.clearSecret();
            }
            onCancelled: (id) => {
                manager.cancelSecret(id);
                rootItem.clearSecret();
            }
        }

        // Inline hidden-network SSID entry.
        HiddenNetworkPanel {
            Layout.fillWidth: true
            Layout.margins: Kirigami.Units.smallSpacing
            visible: full.hiddenEntryActive && full.station
            station: full.station
            onDone: full.hiddenEntryActive = false
        }

        // Transient error/notification line.
        Kirigami.InlineMessage {
            Layout.fillWidth: true
            Layout.margins: Kirigami.Units.smallSpacing
            type: rootItem && rootItem.lastMessageIsError ? Kirigami.MessageType.Error
                                                          : Kirigami.MessageType.Information
            text: rootItem ? rootItem.lastMessage : ""
            visible: text.length > 0 && (Date.now() - (rootItem ? rootItem.messageStamp : 0) < 8000)
            showCloseButton: true
        }

        // NetworkManager is driving iwd for this interface too. Its reaction to a
        // switch made here (Disconnect + its own autoconnect, mid-handshake) is
        // what leaves iwd stuck until `systemctl restart iwd`.
        Kirigami.InlineMessage {
            Layout.fillWidth: true
            Layout.margins: Kirigami.Units.smallSpacing
            type: Kirigami.MessageType.Warning
            visible: full.device !== null && full.device.managedByNetworkManager
            showCloseButton: true
            text: i18n("NetworkManager is also managing %1. Switching networks here races with it and can leave iwd stuck until it is restarted. Let only one of them control Wi-Fi.",
                       full.device ? full.device.name : "")
        }

        // --- "iwd not running" / "no device" placeholder ---
        PlasmaExtras.PlaceholderMessage {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: !manager.available || !full.device
            iconName: "network-wireless-disconnected"
            text: !manager.available ? i18n("iwd is not running")
                                     : i18n("No wireless device found")
            explanation: !manager.available
                ? i18n("Start the iwd service to manage wireless networks.")
                : i18n("Connect a wireless adapter to get started.")
        }

        // --- networks view ---
        NetworkListView {
            visible: full.currentView === "networks" && manager.available && full.device
            Layout.fillWidth: true
            Layout.fillHeight: true
            station: full.station
            device: full.device
        }

        // --- known networks view ---
        KnownNetworksView {
            visible: full.currentView === "known"
            Layout.fillWidth: true
            Layout.fillHeight: true
            model: manager.knownNetworks
        }

        // --- hotspot view ---
        HotspotView {
            visible: full.currentView === "hotspot"
            Layout.fillWidth: true
            Layout.fillHeight: true
            device: full.device
            accessPoint: full.accessPoint
        }

        // --- Easy Connect (DPP) view ---
        EasyConnectView {
            visible: full.currentView === "easyconnect"
            Layout.fillWidth: true
            Layout.fillHeight: true
            device: full.device
            station: full.station
            dpp: full.dpp
        }

        // --- details view ---
        DeviceDetailsView {
            visible: full.currentView === "details"
            Layout.fillWidth: true
            Layout.fillHeight: true
            device: full.device
            station: full.station
        }
    }

    // ---- footer -------------------------------------------------------------
    footer: PlasmaExtras.PlasmoidHeading {
        position: PlasmaExtras.PlasmoidHeading.Position.Footer
        visible: manager.available && full.device
        contentItem: RowLayout {
            spacing: Kirigami.Units.smallSpacing

            PlasmaComponents.ToolButton {
                text: i18n("Known")
                icon.name: "view-list-symbolic"
                checked: full.currentView === "known"
                onClicked: full.currentView = (full.currentView === "known") ? "networks" : "known"
                PlasmaComponents.ToolTip { text: i18n("Manage known networks") }
            }

            PlasmaComponents.ToolButton {
                text: i18n("Hidden")
                icon.name: "view-hidden"
                checked: full.hiddenEntryActive
                enabled: full.station !== null
                onClicked: full.hiddenEntryActive = !full.hiddenEntryActive
                PlasmaComponents.ToolTip { text: i18n("Connect to a hidden network") }
            }

            Item { Layout.fillWidth: true }

            PlasmaComponents.ToolButton {
                icon.name: "network-wireless-hotspot"
                checked: full.currentView === "hotspot"
                visible: full.device && full.device.supportedModes.indexOf("ap") >= 0
                onClicked: full.currentView = (full.currentView === "hotspot") ? "networks" : "hotspot"
                PlasmaComponents.ToolTip { text: i18n("Wi-Fi hotspot") }
            }

            PlasmaComponents.ToolButton {
                icon.name: "view-barcode-qr"
                checked: full.currentView === "easyconnect"
                visible: full.dpp !== null
                onClicked: full.currentView = (full.currentView === "easyconnect") ? "networks" : "easyconnect"
                PlasmaComponents.ToolTip { text: i18n("Wi-Fi Easy Connect (QR code)") }
            }

            PlasmaComponents.ToolButton {
                icon.name: "documentinfo"
                checked: full.currentView === "details"
                onClicked: full.currentView = (full.currentView === "details") ? "networks" : "details"
                PlasmaComponents.ToolTip { text: i18n("Device details && diagnostics") }
            }

            PlasmaComponents.ToolButton {
                icon.name: "configure"
                visible: Plasmoid.hasConfigurationInterface
                onClicked: {
                    const action = Plasmoid.internalAction("configure");
                    if (action) {
                        action.trigger();
                    }
                }
                PlasmaComponents.ToolTip { text: i18n("Configure…") }
            }
        }
    }

}
