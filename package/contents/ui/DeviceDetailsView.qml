/*
 *  plasma-iwd — device details, mode switching and diagnostics.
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
    property var station
    property var diagnostics: ({})

    Connections {
        target: scroll.device
        ignoreUnknownSignals: true
        function onDiagnosticsReady(data) {
            scroll.diagnostics = data;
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

            Kirigami.FormLayout {
                Layout.fillWidth: true
                visible: scroll.device !== null

                PlasmaComponents.Label {
                    Kirigami.FormData.label: i18n("Interface:")
                    text: scroll.device ? scroll.device.name : ""
                }
                PlasmaComponents.Label {
                    Kirigami.FormData.label: i18n("MAC address:")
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

            RowLayout {
                Layout.fillWidth: true
                visible: scroll.device && scroll.device.canDiagnose
                PlasmaComponents.Button {
                    text: i18n("Refresh diagnostics")
                    icon.name: "documentinfo"
                    onClicked: scroll.device.requestDiagnostics()
                }
            }

            // Diagnostics key/value dump.
            Kirigami.FormLayout {
                Layout.fillWidth: true
                visible: diagRepeater.count > 0

                Repeater {
                    id: diagRepeater
                    model: {
                        const out = [];
                        for (const key in scroll.diagnostics) {
                            out.push({ "key": key, "value": String(scroll.diagnostics[key]) });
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
}
