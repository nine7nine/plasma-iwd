# plasma-iwd backend — C++/QtDBus glue exposed to QML as io.github.iwd.backend
# SPDX-License-Identifier: GPL-3.0-or-later

ecm_add_qml_module(iwdbackend
    URI "io.github.iwd.backend"
    GENERATE_PLUGIN_SOURCE
)

target_sources(iwdbackend PRIVATE
    dbustypes.cpp
    objectmanager.cpp
    networkmodel.cpp
    knownnetworkmodel.cpp
    iwdaccesspoint.cpp
    iwddpp.cpp
    iwdstation.cpp
    iwddevice.cpp
    agent.cpp
    signallevelagent.cpp
    iwdmanager.cpp
)

target_link_libraries(iwdbackend PRIVATE
    Qt6::Core
    Qt6::DBus
    Qt6::Network
    Qt6::Qml
    KF6::I18n
)

ecm_finalize_qml_module(iwdbackend)
