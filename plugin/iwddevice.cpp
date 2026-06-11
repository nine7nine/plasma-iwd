/*
 *  plasma-iwd — Device wrapper implementation.
 *  Copyright 2026 and contributors — GPL-3.0-or-later
 */

#include "iwddevice.h"
#include "iwdaccesspoint.h"
#include "iwdconstants.h"
#include "iwdstation.h"
#include "objectmanager.h"

#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>

IwdDevice::IwdDevice(ObjectManager *om, const QString &path,
                     const QString &signalAgentPath, QObject *parent)
    : QObject(parent)
    , m_om(om)
    , m_path(path)
    , m_signalAgentPath(signalAgentPath)
{
    connect(m_om, &ObjectManager::interfaceAdded, this, &IwdDevice::onInterfaceAdded);
    connect(m_om, &ObjectManager::interfaceRemoved, this, &IwdDevice::onInterfaceRemoved);
    connect(m_om, &ObjectManager::propertiesChanged, this, &IwdDevice::onPropertiesChanged);
    syncSubInterfaces();
}

QString IwdDevice::name() const
{
    return m_om->property(m_path, QString::fromLatin1(Iwd::IfaceDevice), QStringLiteral("Name")).toString();
}

QString IwdDevice::address() const
{
    return m_om->property(m_path, QString::fromLatin1(Iwd::IfaceDevice), QStringLiteral("Address")).toString();
}

QString IwdDevice::mode() const
{
    return m_om->property(m_path, QString::fromLatin1(Iwd::IfaceDevice), QStringLiteral("Mode")).toString();
}

bool IwdDevice::powered() const
{
    return m_om->property(m_path, QString::fromLatin1(Iwd::IfaceDevice), QStringLiteral("Powered")).toBool();
}

QString IwdDevice::adapterPath() const
{
    return m_om->property(m_path, QString::fromLatin1(Iwd::IfaceDevice), QStringLiteral("Adapter")).toString();
}

QStringList IwdDevice::supportedModes() const
{
    return m_om->property(adapterPath(), QString::fromLatin1(Iwd::IfaceAdapter),
                          QStringLiteral("SupportedModes")).toStringList();
}

QString IwdDevice::adapterName() const
{
    return m_om->property(adapterPath(), QString::fromLatin1(Iwd::IfaceAdapter), QStringLiteral("Name")).toString();
}

QString IwdDevice::adapterModel() const
{
    return m_om->property(adapterPath(), QString::fromLatin1(Iwd::IfaceAdapter), QStringLiteral("Model")).toString();
}

QString IwdDevice::adapterVendor() const
{
    return m_om->property(adapterPath(), QString::fromLatin1(Iwd::IfaceAdapter), QStringLiteral("Vendor")).toString();
}

bool IwdDevice::adapterPowered() const
{
    return m_om->property(adapterPath(), QString::fromLatin1(Iwd::IfaceAdapter), QStringLiteral("Powered")).toBool();
}

bool IwdDevice::canDiagnose() const
{
    return m_om->hasInterface(m_path, QString::fromLatin1(Iwd::IfaceStationDiagnostic))
        || m_om->hasInterface(m_path, QString::fromLatin1(Iwd::IfaceApDiagnostic));
}

void IwdDevice::setShowHidden(bool show)
{
    m_showHidden = show;
    if (m_station) {
        m_station->setShowHidden(show);
    }
}

void IwdDevice::setPowered(bool powered)
{
    m_om->setProperty(m_path, QString::fromLatin1(Iwd::IfaceDevice), QStringLiteral("Powered"), powered);
}

void IwdDevice::setAdapterPowered(bool powered)
{
    m_om->setProperty(adapterPath(), QString::fromLatin1(Iwd::IfaceAdapter), QStringLiteral("Powered"), powered);
}

void IwdDevice::setMode(const QString &mode)
{
    m_om->setProperty(m_path, QString::fromLatin1(Iwd::IfaceDevice), QStringLiteral("Mode"), mode);
}

void IwdDevice::requestDiagnostics()
{
    const QString iface = m_om->hasInterface(m_path, QString::fromLatin1(Iwd::IfaceApDiagnostic))
        ? QString::fromLatin1(Iwd::IfaceApDiagnostic)
        : QString::fromLatin1(Iwd::IfaceStationDiagnostic);

    QDBusMessage call = QDBusMessage::createMethodCall(m_om->service(), m_path, iface,
                                                       QStringLiteral("GetDiagnostics"));
    auto *watcher = new QDBusPendingCallWatcher(m_om->bus().asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        QDBusPendingReply<QVariantMap> reply = *w;
        if (reply.isError()) {
            Q_EMIT diagnosticsReady({});
            return;
        }
        Q_EMIT diagnosticsReady(reply.value());
    });
}

void IwdDevice::syncSubInterfaces()
{
    const bool hasStation = m_om->hasInterface(m_path, QString::fromLatin1(Iwd::IfaceStation));
    const bool hasAp = m_om->hasInterface(m_path, QString::fromLatin1(Iwd::IfaceAccessPoint));
    bool changed = false;

    if (hasStation && !m_station) {
        m_station = new IwdStation(m_om, m_path, m_signalAgentPath, this);
        m_station->setShowHidden(m_showHidden);
        changed = true;
    } else if (!hasStation && m_station) {
        m_station->deleteLater();
        m_station = nullptr;
        changed = true;
    }

    if (hasAp && !m_accessPoint) {
        m_accessPoint = new IwdAccessPoint(m_om, m_path, this);
        changed = true;
    } else if (!hasAp && m_accessPoint) {
        m_accessPoint->deleteLater();
        m_accessPoint = nullptr;
        changed = true;
    }

    if (changed) {
        Q_EMIT interfacesChanged();
    }
}

void IwdDevice::onInterfaceAdded(const QString &path, const QString &iface, const QVariantMap &props)
{
    Q_UNUSED(props)
    if (path != m_path) {
        return;
    }
    if (iface == QLatin1String(Iwd::IfaceStation) || iface == QLatin1String(Iwd::IfaceAccessPoint)) {
        syncSubInterfaces();
    } else if (iface == QLatin1String(Iwd::IfaceStationDiagnostic) ||
               iface == QLatin1String(Iwd::IfaceApDiagnostic)) {
        Q_EMIT interfacesChanged();
    }
}

void IwdDevice::onInterfaceRemoved(const QString &path, const QString &iface)
{
    if (path != m_path) {
        return;
    }
    if (iface == QLatin1String(Iwd::IfaceStation) || iface == QLatin1String(Iwd::IfaceAccessPoint)) {
        syncSubInterfaces();
    } else if (iface == QLatin1String(Iwd::IfaceStationDiagnostic) ||
               iface == QLatin1String(Iwd::IfaceApDiagnostic)) {
        Q_EMIT interfacesChanged();
    }
}

void IwdDevice::onPropertiesChanged(const QString &path, const QString &iface,
                                    const QVariantMap &changed, const QStringList &invalidated)
{
    Q_UNUSED(changed)
    Q_UNUSED(invalidated)
    if (path == m_path && iface == QLatin1String(Iwd::IfaceDevice)) {
        Q_EMIT deviceChanged();
    } else if (path == adapterPath() && iface == QLatin1String(Iwd::IfaceAdapter)) {
        Q_EMIT adapterChanged();
    }
}
