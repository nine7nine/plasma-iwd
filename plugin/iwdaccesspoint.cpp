/*
 *  plasma-iwd — AccessPoint wrapper implementation.
 *  Copyright 2026 and contributors — GPL-3.0-or-later
 */

#include "iwdaccesspoint.h"
#include "iwdconstants.h"
#include "objectmanager.h"

IwdAccessPoint::IwdAccessPoint(ObjectManager *om, const QString &path, QObject *parent)
    : QObject(parent)
    , m_om(om)
    , m_path(path)
{
    connect(m_om, &ObjectManager::propertiesChanged, this, &IwdAccessPoint::onPropertiesChanged);
}

bool IwdAccessPoint::started() const
{
    return m_om->property(m_path, QString::fromLatin1(Iwd::IfaceAccessPoint), QStringLiteral("Started")).toBool();
}

QString IwdAccessPoint::name() const
{
    return m_om->property(m_path, QString::fromLatin1(Iwd::IfaceAccessPoint), QStringLiteral("Name")).toString();
}

QString IwdAccessPoint::frequency() const
{
    const QVariant f = m_om->property(m_path, QString::fromLatin1(Iwd::IfaceAccessPoint), QStringLiteral("Frequency"));
    return f.isValid() ? QString::number(f.toUInt()) : QString();
}

void IwdAccessPoint::start(const QString &ssid, const QString &passphrase)
{
    if (ssid.isEmpty() || passphrase.isEmpty()) {
        return;
    }
    m_om->callMethod(m_path, QString::fromLatin1(Iwd::IfaceAccessPoint), QStringLiteral("Start"),
                     {ssid, passphrase}, QStringLiteral("Start access point %1").arg(ssid));
}

void IwdAccessPoint::stop()
{
    m_om->callMethod(m_path, QString::fromLatin1(Iwd::IfaceAccessPoint), QStringLiteral("Stop"),
                     {}, QStringLiteral("Stop access point"));
}

void IwdAccessPoint::onPropertiesChanged(const QString &path, const QString &iface,
                                         const QVariantMap &changedProps, const QStringList &invalidated)
{
    Q_UNUSED(changedProps)
    Q_UNUSED(invalidated)
    if (path == m_path && iface == QLatin1String(Iwd::IfaceAccessPoint)) {
        Q_EMIT changed();
    }
}
