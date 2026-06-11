/*
 *  plasma-iwd — manage saved (known) networks.
 *  Copyright 2026 and contributors — GPL-3.0-or-later
 */

import QtQuick
import QtQuick.Layouts

import org.kde.plasma.components as PlasmaComponents
import org.kde.plasma.extras as PlasmaExtras
import org.kde.kirigami as Kirigami

PlasmaComponents.ScrollView {
    id: scroll

    property var model

    contentItem: ListView {
        id: list
        model: scroll.model
        clip: true
        reuseItems: true

        PlasmaExtras.PlaceholderMessage {
            anchors.centerIn: parent
            width: parent.width - Kirigami.Units.gridUnit * 4
            visible: list.count === 0
            iconName: "view-list-symbolic"
            text: i18n("No known networks")
            explanation: i18n("Networks you connect to are remembered here.")
        }

        delegate: PlasmaComponents.ItemDelegate {
            width: ListView.view.width
            hoverEnabled: true

            contentItem: RowLayout {
                spacing: Kirigami.Units.smallSpacing

                Kirigami.Icon {
                    source: model.secured ? "network-wireless-secure-signal" : "network-wireless"
                    implicitWidth: Kirigami.Units.iconSizes.smallMedium
                    implicitHeight: Kirigami.Units.iconSizes.smallMedium
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 0
                    PlasmaComponents.Label {
                        Layout.fillWidth: true
                        text: model.hidden ? i18n("%1 (hidden)", model.name) : model.name
                        elide: Text.ElideRight
                    }
                    PlasmaExtras.DescriptiveLabel {
                        Layout.fillWidth: true
                        font: Kirigami.Theme.smallFont
                        elide: Text.ElideRight
                        visible: text.length > 0
                        text: model.lastConnected.length > 0
                              ? i18n("Last used: %1", model.lastConnected)
                              : i18n("Never connected")
                    }
                }

                PlasmaComponents.Label {
                    text: i18n("Auto")
                    font: Kirigami.Theme.smallFont
                    opacity: 0.7
                }
                PlasmaComponents.Switch {
                    checked: model.autoConnect
                    onToggled: scroll.model.setAutoConnect(index, checked)
                    PlasmaComponents.ToolTip { text: i18n("Connect automatically") }
                }

                PlasmaComponents.ToolButton {
                    icon.name: "edit-delete-remove"
                    onClicked: scroll.model.forget(index)
                    PlasmaComponents.ToolTip { text: i18n("Forget this network") }
                }
            }
        }
    }
}
