/*
 *  plasma-iwd — net.connman.iwd.SignalLevelAgent implementation.
 *  Copyright 2026 and contributors — GPL-3.0-or-later
 */

#include "signallevelagent.h"
#include "iwdconstants.h"

#include <QDBusConnection>
#include <QDebug>

SignalLevelAgent::SignalLevelAgent(QObject *parent)
    : QObject(parent)
{
}

QString SignalLevelAgent::path() const
{
    return QString::fromLatin1(Iwd::SignalAgentPath);
}

bool SignalLevelAgent::registerOnBus()
{
    if (m_registered) {
        return true;
    }
    m_registered = QDBusConnection::systemBus().registerObject(
        path(), this, QDBusConnection::ExportAllSlots);
    if (!m_registered) {
        qWarning() << "plasma-iwd: failed to register signal level agent";
    }
    return m_registered;
}

void SignalLevelAgent::Changed(const QDBusObjectPath &device, uchar level)
{
    Q_EMIT levelChanged(device.path(), int(level));
}

void SignalLevelAgent::Release(const QDBusObjectPath &device)
{
    Q_EMIT released(device.path());
}
