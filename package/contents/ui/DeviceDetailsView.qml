/*
 *  plasma-iwd — connection dashboard + device details / mode switching.
 *  Copyright 2026 and contributors — GPL-3.0-or-later
 *
 *  The top card shows live link diagnostics (RSSI, Tx/Rx rate, band, 802.11
 *  mode, cipher, uptime) polled from iwd's StationDiagnostic while this view is
 *  visible and connected. Below it: interface/adapter info and mode switching.
 */

import QtQuick
import QtQuick.Layouts

import org.kde.plasma.components as PlasmaComponents
import org.kde.plasma.extras as PlasmaExtras
import org.kde.kirigami as Kirigami

PlasmaComponents.ScrollView {
    id: scroll

    property var device
    property var station

    readonly property var diag: (station && station.connected) ? station.diagnostics : ({})
    property bool showRaw: false

    readonly property var net: (station && station.connected && device) ? device.networkConfig : ({})

    // Poll live diagnostics + network config ~every 2s, but only while this page
    // is on-screen and connected — no wakeups when collapsed or on another tab.
    Timer {
        interval: 2000
        repeat: true
        triggeredOnStart: true
        running: scroll.visible && station && station.connected
        onTriggered: {
            if (station) station.refreshDiagnostics();
            if (device) device.refreshNetworkConfig();
        }
    }

    function modeLabel(mode) {
        switch (mode) {
        case "station": return i18n("Wi-Fi client (station)");
        case "ap": return i18n("Access point");
        case "ad-hoc": return i18n("Ad-hoc");
        default: return mode;
        }
    }
    function band(freq) {
        if (!freq) return "";
        if (freq < 2500) return i18n("2.4 GHz");
        if (freq < 5925) return i18n("5 GHz");
        return i18n("6 GHz");
    }
    function mbps(rate) {           // iwd reports bitrate in units of 100 kbit/s
        return (rate && rate > 0) ? i18n("%1 Mbps", Math.round(rate / 10)) : "—";
    }
    function duration(sec) {
        if (sec === undefined || sec === null) return "";
        sec = Math.floor(sec);
        const h = Math.floor(sec / 3600);
        const m = Math.floor((sec % 3600) / 60);
        const s = sec % 60;
        if (h > 0) return i18n("%1h %2m", h, m);
        if (m > 0) return i18n("%1m %2s", m, s);
        return i18n("%1s", s);
    }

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

            // ---- live connection card -------------------------------------
            Rectangle {
                Layout.fillWidth: true
                visible: station && station.connected
                implicitHeight: card.implicitHeight + Kirigami.Units.largeSpacing * 2
                radius: Kirigami.Units.cornerRadius
                color: Kirigami.Theme.backgroundColor
                border.color: Kirigami.ColorUtils.linearInterpolation(
                    Kirigami.Theme.backgroundColor, Kirigami.Theme.textColor, 0.15)
                border.width: 1
                Kirigami.Theme.colorSet: Kirigami.Theme.View

                ColumnLayout {
                    id: card
                    anchors.fill: parent
                    anchors.margins: Kirigami.Units.largeSpacing
                    spacing: Kirigami.Units.smallSpacing

                    // header: signal glyph + SSID + band/channel
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: Kirigami.Units.smallSpacing

                        Kirigami.Icon {
                            implicitWidth: Kirigami.Units.iconSizes.medium
                            implicitHeight: Kirigami.Units.iconSizes.medium
                            source: {
                                const names = ["network-wireless-signal-excellent",
                                               "network-wireless-signal-good",
                                               "network-wireless-signal-ok",
                                               "network-wireless-signal-weak",
                                               "network-wireless-signal-none"];
                                const lvl = (station && station.signalLevel >= 0 && station.signalLevel <= 4)
                                            ? station.signalLevel : 1;
                                return names[lvl];
                            }
                        }
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 0
                            Kirigami.Heading {
                                Layout.fillWidth: true
                                level: 3
                                elide: Text.ElideRight
                                text: station ? station.connectedNetworkName : ""
                            }
                            PlasmaExtras.DescriptiveLabel {
                                Layout.fillWidth: true
                                font: Kirigami.Theme.smallFont
                                text: {
                                    var parts = [];
                                    if (scroll.diag.Frequency) parts.push(scroll.band(scroll.diag.Frequency));
                                    if (scroll.diag.Channel) parts.push(i18n("ch %1", scroll.diag.Channel));
                                    if (scroll.diag.RxMode) parts.push(scroll.diag.RxMode);
                                    return parts.join(" · ");
                                }
                            }
                        }
                    }

                    Kirigami.Separator { Layout.fillWidth: true }

                    // stat grid
                    GridLayout {
                        Layout.fillWidth: true
                        columns: 2
                        rowSpacing: Kirigami.Units.smallSpacing
                        columnSpacing: Kirigami.Units.largeSpacing

                        // download / upload link rate
                        StatCell {
                            label: i18n("Receive")
                            value: scroll.mbps(scroll.diag.RxBitrate)
                            icon: "go-down-symbolic"
                        }
                        StatCell {
                            label: i18n("Transmit")
                            value: scroll.mbps(scroll.diag.TxBitrate)
                            icon: "go-up-symbolic"
                        }
                        StatCell {
                            label: i18n("Signal")
                            value: (scroll.diag.RSSI !== undefined)
                                   ? i18n("%1 dBm", scroll.diag.RSSI) : "—"
                            icon: "network-wireless-signal-good-symbolic"
                        }
                        StatCell {
                            label: i18n("Connected for")
                            value: scroll.duration(scroll.diag.ConnectedTime)
                            icon: "chronometer-symbolic"
                        }
                    }

                    // security + BSSID, full width
                    Kirigami.FormLayout {
                        Layout.fillWidth: true
                        PlasmaComponents.Label {
                            Kirigami.FormData.label: i18n("Security:")
                            visible: scroll.diag.Security !== undefined
                            text: {
                                var s = scroll.diag.Security || "";
                                if (scroll.diag.PairwiseCipher) s += " · " + scroll.diag.PairwiseCipher;
                                return s;
                            }
                        }
                        PlasmaComponents.Label {
                            Kirigami.FormData.label: i18n("Access point:")
                            visible: scroll.diag.ConnectedBss !== undefined
                            font.family: "monospace"
                            text: scroll.diag.ConnectedBss || ""
                        }

                        Kirigami.Separator { Kirigami.FormData.isSection: true }

                        PlasmaComponents.Label {
                            Kirigami.FormData.label: i18n("IP address:")
                            visible: text.length > 0
                            font.family: "monospace"
                            text: scroll.net.ipv4 || ""
                        }
                        PlasmaComponents.Label {
                            Kirigami.FormData.label: i18n("IPv6:")
                            visible: text.length > 0
                            font.family: "monospace"
                            text: scroll.net.ipv6 || ""
                        }
                        PlasmaComponents.Label {
                            Kirigami.FormData.label: i18n("Gateway:")
                            visible: text.length > 0
                            font.family: "monospace"
                            text: scroll.net.gateway || ""
                        }
                        PlasmaComponents.Label {
                            Kirigami.FormData.label: i18n("DNS:")
                            visible: text.length > 0
                            text: scroll.net.dns || ""
                        }
                    }
                }
            }

            // ---- device / adapter form ------------------------------------
            Kirigami.FormLayout {
                Layout.fillWidth: true
                visible: scroll.device !== null

                PlasmaComponents.Label {
                    Kirigami.FormData.label: i18n("Interface:")
                    text: scroll.device ? scroll.device.name : ""
                }
                PlasmaComponents.Label {
                    Kirigami.FormData.label: i18n("MAC address:")
                    font.family: "monospace"
                    text: scroll.device ? scroll.device.address : ""
                }
                PlasmaComponents.ComboBox {
                    Kirigami.FormData.label: i18n("Mode:")
                    model: scroll.device ? scroll.device.supportedModes : []
                    enabled: count > 1
                    displayText: scroll.device ? scroll.modeLabel(scroll.device.mode) : ""
                    delegate: PlasmaComponents.ItemDelegate {
                        width: parent ? parent.width : implicitWidth
                        text: scroll.modeLabel(modelData)
                        onClicked: {
                            if (scroll.device && scroll.device.mode !== modelData) {
                                scroll.device.setMode(modelData);
                            }
                        }
                    }
                }

                Kirigami.Separator { Kirigami.FormData.isSection: true }

                PlasmaComponents.Label {
                    Kirigami.FormData.label: i18n("Adapter:")
                    text: scroll.device ? scroll.device.adapterName : ""
                }
                PlasmaComponents.Label {
                    Kirigami.FormData.label: i18n("Vendor:")
                    visible: scroll.device && scroll.device.adapterVendor.length > 0
                    text: scroll.device ? scroll.device.adapterVendor : ""
                }
                PlasmaComponents.Label {
                    Kirigami.FormData.label: i18n("Model:")
                    visible: scroll.device && scroll.device.adapterModel.length > 0
                    text: scroll.device ? scroll.device.adapterModel : ""
                }
                PlasmaComponents.Switch {
                    Kirigami.FormData.label: i18n("Hardware enabled:")
                    checked: scroll.device && scroll.device.adapterPowered
                    onToggled: if (scroll.device) scroll.device.setAdapterPowered(checked)
                }
            }

            // ---- raw diagnostics (power users) ----------------------------
            PlasmaComponents.Button {
                Layout.fillWidth: true
                visible: station && station.connected && rawRepeater.count > 0
                flat: true
                checkable: true
                checked: scroll.showRaw
                icon.name: scroll.showRaw ? "arrow-down" : "arrow-right"
                text: i18n("All diagnostics")
                onToggled: scroll.showRaw = checked
            }
            Kirigami.FormLayout {
                Layout.fillWidth: true
                visible: scroll.showRaw && station && station.connected
                Repeater {
                    id: rawRepeater
                    model: {
                        const out = [];
                        for (const key in scroll.diag) {
                            out.push({ "key": key, "value": String(scroll.diag[key]) });
                        }
                        return out;
                    }
                    delegate: PlasmaComponents.Label {
                        Kirigami.FormData.label: modelData.key + ":"
                        text: modelData.value
                        elide: Text.ElideRight
                        Layout.maximumWidth: Kirigami.Units.gridUnit * 12
                    }
                }
            }
        }
    }

    // Small labelled stat with an icon, used in the connection card grid.
    component StatCell: RowLayout {
        property string label
        property string value
        property string icon
        Layout.fillWidth: true
        spacing: Kirigami.Units.smallSpacing
        Kirigami.Icon {
            source: icon
            implicitWidth: Kirigami.Units.iconSizes.small
            implicitHeight: Kirigami.Units.iconSizes.small
            opacity: 0.7
        }
        ColumnLayout {
            spacing: 0
            PlasmaExtras.DescriptiveLabel {
                text: label
                font: Kirigami.Theme.smallFont
            }
            PlasmaComponents.Label {
                text: value
                font.weight: Font.Bold
            }
        }
    }
}
