/*
 *  plasma-iwd — Device wrapper implementation.
 *  Copyright 2026 and contributors — GPL-3.0-or-later
 */

#include "iwddevice.h"
#include "iwdaccesspoint.h"
#include "iwdconstants.h"
#include "iwdstation.h"
#include "objectmanager.h"

#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QDBusVariant>
#include <QFile>
#include <QHostAddress>
#include <QNetworkInterface>
#include <QTextStream>

namespace {

// Default IPv4 gateway for `iface`, read from the kernel routing table.
// /proc/net/route stores the gateway as a little-endian hex word.
QString defaultGatewayV4(const QString &iface)
{
    QFile f(QStringLiteral("/proc/net/route"));
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return {};
    }
    QTextStream in(&f);
    in.readLine(); // header
    for (QString line = in.readLine(); !line.isNull(); line = in.readLine()) {
        const QStringList c = line.simplified().split(QLatin1Char(' '));
        // Iface Destination Gateway Flags ...
        if (c.size() < 4 || c[0] != iface || c[1] != QLatin1String("00000000")) {
            continue;
        }
        bool ok = false;
        const quint32 g = c[2].toUInt(&ok, 16);
        if (!ok || g == 0) {
            continue;
        }
        return QStringLiteral("%1.%2.%3.%4")
            .arg(g & 0xFF).arg((g >> 8) & 0xFF).arg((g >> 16) & 0xFF).arg((g >> 24) & 0xFF);
    }
    return {};
}

// Nameservers from /etc/resolv.conf (may be a stub resolver like 127.0.0.53).
QStringList dnsServers()
{
    QStringList out;
    QFile f(QStringLiteral("/etc/resolv.conf"));
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return out;
    }
    QTextStream in(&f);
    for (QString line = in.readLine(); !line.isNull(); line = in.readLine()) {
        line = line.trimmed();
        if (line.startsWith(QLatin1String("nameserver"))) {
            const QStringList p = line.simplified().split(QLatin1Char(' '));
            if (p.size() >= 2) {
                out << p[1];
            }
        }
    }
    return out;
}

constexpr char NmService[] = "org.freedesktop.NetworkManager";

} // namespace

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

    auto *nmWatcher = new QDBusServiceWatcher(QString::fromLatin1(NmService), m_om->bus(),
                                              QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(nmWatcher, &QDBusServiceWatcher::serviceOwnerChanged,
            this, &IwdDevice::refreshNetworkManagerState);
    refreshNetworkManagerState();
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

void IwdDevice::refreshNetworkConfig()
{
    const QString iface = name();
    QVariantMap cfg;

    const QNetworkInterface ni = QNetworkInterface::interfaceFromName(iface);
    QStringList v4;
    QStringList v6;
    for (const QNetworkAddressEntry &entry : ni.addressEntries()) {
        const QHostAddress ip = entry.ip();
        if (ip.isNull()) {
            continue;
        }
        const QString withPrefix = ip.toString() + QLatin1Char('/') + QString::number(entry.prefixLength());
        if (ip.protocol() == QAbstractSocket::IPv4Protocol) {
            v4 << withPrefix;
        } else if (ip.protocol() == QAbstractSocket::IPv6Protocol && !ip.isLinkLocal()) {
            v6 << withPrefix;
        }
    }

    cfg.insert(QStringLiteral("ipv4"), v4.join(QStringLiteral(", ")));
    cfg.insert(QStringLiteral("ipv6"), v6.join(QStringLiteral(", ")));
    cfg.insert(QStringLiteral("gateway"), defaultGatewayV4(iface));
    cfg.insert(QStringLiteral("dns"), dnsServers().join(QStringLiteral(", ")));

    if (cfg != m_networkConfig) {
        m_networkConfig = cfg;
        Q_EMIT networkConfigChanged();
    }
}

void IwdDevice::refreshNetworkManagerState()
{
    const QString iface = name();
    if (iface.isEmpty()) {
        setNmManaged(false);
        return;
    }

    QDBusMessage lookup = QDBusMessage::createMethodCall(
        QString::fromLatin1(NmService), QStringLiteral("/org/freedesktop/NetworkManager"),
        QString::fromLatin1(NmService), QStringLiteral("GetDeviceByIpIface"));
    lookup << iface;
    // Never let a probe D-Bus-activate NetworkManager if it is installed but stopped.
    lookup.setAutoStartService(false);

    auto *watcher = new QDBusPendingCallWatcher(m_om->bus().asyncCall(lookup), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        QDBusPendingReply<QDBusObjectPath> reply = *w;
        if (reply.isError()) {
            // NM not running, or it does not know this interface.
            setNmManaged(false);
            return;
        }

        QDBusMessage get = QDBusMessage::createMethodCall(
            QString::fromLatin1(NmService), reply.value().path(),
            QString::fromLatin1(Iwd::IfaceProperties), QStringLiteral("Get"));
        get << QStringLiteral("org.freedesktop.NetworkManager.Device") << QStringLiteral("Managed");
        get.setAutoStartService(false);

        auto *w2 = new QDBusPendingCallWatcher(m_om->bus().asyncCall(get), this);
        connect(w2, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w2) {
            w2->deleteLater();
            QDBusPendingReply<QDBusVariant> managed = *w2;
            setNmManaged(!managed.isError() && managed.value().variant().toBool());
        });
    });
}

void IwdDevice::setNmManaged(bool managed)
{
    if (m_nmManaged == managed) {
        return;
    }
    m_nmManaged = managed;
    Q_EMIT networkManagerChanged();
}

void IwdDevice::syncSubInterfaces()
{
    const bool hasStation = m_om->hasInterface(m_path, QString::fromLatin1(Iwd::IfaceStation));
    const bool hasAp = m_om->hasInterface(m_path, QString::fromLatin1(Iwd::IfaceAccessPoint));
    const bool hasDpp = m_om->hasInterface(m_path, QString::fromLatin1(Iwd::IfaceDpp));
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

    if (hasDpp && !m_dpp) {
        m_dpp = new IwdDpp(m_om, m_path, this);
        changed = true;
    } else if (!hasDpp && m_dpp) {
        m_dpp->deleteLater();
        m_dpp = nullptr;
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
    if (iface == QLatin1String(Iwd::IfaceStation) || iface == QLatin1String(Iwd::IfaceAccessPoint) ||
        iface == QLatin1String(Iwd::IfaceDpp)) {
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
    if (iface == QLatin1String(Iwd::IfaceStation) || iface == QLatin1String(Iwd::IfaceAccessPoint) ||
        iface == QLatin1String(Iwd::IfaceDpp)) {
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
