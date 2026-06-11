/*
 *  plasma-iwd — D-Bus container types used by the ObjectManager API.
 *  Copyright 2026 and contributors — GPL-3.0-or-later
 */

#pragma once

#include <QDBusObjectPath>
#include <QMap>
#include <QString>
#include <QVariantMap>

// a{sa{sv}} — interface name -> (property name -> value)
using InterfaceMap = QMap<QString, QVariantMap>;

// a{oa{sa{sv}}} — object path -> InterfaceMap, as returned by GetManagedObjects.
using ManagedObjectMap = QMap<QDBusObjectPath, InterfaceMap>;

Q_DECLARE_METATYPE(InterfaceMap)
Q_DECLARE_METATYPE(ManagedObjectMap)

// Registers the above with QtDBus so they marshal/demarshal automatically.
// Safe to call more than once.
void iwd_registerDBusTypes();
