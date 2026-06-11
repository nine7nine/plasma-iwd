/*
 *  plasma-iwd — D-Bus metatype registration.
 *  Copyright 2026 and contributors — GPL-3.0-or-later
 */

#include "dbustypes.h"

#include <QDBusMetaType>

void iwd_registerDBusTypes()
{
    static bool done = false;
    if (done) {
        return;
    }
    done = true;

    qDBusRegisterMetaType<InterfaceMap>();
    qDBusRegisterMetaType<ManagedObjectMap>();
    // 'an' — the int16 threshold array handed to RegisterSignalLevelAgent.
    qDBusRegisterMetaType<QList<qint16>>();
}
