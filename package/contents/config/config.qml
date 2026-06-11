/*
 *  plasma-iwd — configuration page registry.
 *  Copyright 2026 and contributors — GPL-3.0-or-later
 */

import QtQuick
import org.kde.plasma.configuration

ConfigModel {
    ConfigCategory {
        name: i18n("General")
        icon: "network-wireless"
        source: "ConfigGeneral.qml"
    }
}
