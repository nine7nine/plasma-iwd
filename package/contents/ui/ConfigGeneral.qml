/*
 *  plasma-iwd — General configuration page.
 *  Copyright 2026 and contributors — GPL-3.0-or-later
 */

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

import org.kde.kirigami as Kirigami

Kirigami.FormLayout {
    id: page

    property alias cfg_showHiddenNetworks: showHidden.checked
    property alias cfg_scanOnOpen: scanOnOpen.checked
    property alias cfg_showSignalStrength: showSignal.checked

    QQC2.CheckBox {
        id: scanOnOpen
        Kirigami.FormData.label: i18n("Behavior:")
        text: i18n("Scan for networks when the widget is opened")
    }

    QQC2.CheckBox {
        id: showHidden
        text: i18n("Show hidden access points in the network list")
    }

    QQC2.CheckBox {
        id: showSignal
        text: i18n("Show live signal strength on the panel icon")
    }
}
