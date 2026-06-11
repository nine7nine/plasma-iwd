/*
 *  plasma-iwd — DeviceProvisioning (DPP) wrapper implementation.
 *  Copyright 2026 and contributors — GPL-3.0-or-later
 */

#include "iwddpp.h"
#include "iwdconstants.h"
#include "objectmanager.h"

IwdDpp::IwdDpp(ObjectManager *om, const QString &path, QObject *parent)
    : QObject(parent)
    , m_om(om)
    , m_path(path)
{
    connect(m_om, &ObjectManager::propertiesChanged, this, &IwdDpp::onPropertiesChanged);
}

bool IwdDpp::started() const
{
    return m_om->property(m_path, QString::fromLatin1(Iwd::IfaceDpp), QStringLiteral("Started")).toBool();
}

QString IwdDpp::role() const
{
    return m_om->property(m_path, QString::fromLatin1(Iwd::IfaceDpp), QStringLiteral("Role")).toString();
}

QString IwdDpp::uri() const
{
    return m_om->property(m_path, QString::fromLatin1(Iwd::IfaceDpp), QStringLiteral("URI")).toString();
}

void IwdDpp::startEnrollee()
{
    m_om->callMethod(m_path, QString::fromLatin1(Iwd::IfaceDpp), QStringLiteral("StartEnrollee"),
                     {}, QStringLiteral("Start Easy Connect (enrollee)"));
}

void IwdDpp::startConfigurator()
{
    m_om->callMethod(m_path, QString::fromLatin1(Iwd::IfaceDpp), QStringLiteral("StartConfigurator"),
                     {}, QStringLiteral("Start Easy Connect (configurator)"));
}

void IwdDpp::stop()
{
    m_om->callMethod(m_path, QString::fromLatin1(Iwd::IfaceDpp), QStringLiteral("Stop"),
                     {}, QStringLiteral("Stop Easy Connect"));
}

void IwdDpp::onPropertiesChanged(const QString &path, const QString &iface,
                                 const QVariantMap &changedProps, const QStringList &invalidated)
{
    Q_UNUSED(changedProps)
    Q_UNUSED(invalidated)
    if (path == m_path && iface == QLatin1String(Iwd::IfaceDpp)) {
        Q_EMIT changed();
    }
}
