/*
 *  plasma-iwd — Station wrapper implementation.
 *  Copyright 2026 and contributors — GPL-3.0-or-later
 */

#include "iwdstation.h"
#include "iwdconstants.h"
#include "objectmanager.h"

#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>

IwdStation::IwdStation(ObjectManager *om, const QString &path,
                       const QString &signalAgentPath, QObject *parent)
    : QObject(parent)
    , m_om(om)
    , m_path(path)
    , m_signalAgentPath(signalAgentPath)
    , m_networks(new NetworkModel(om, this))
{
    connect(m_om, &ObjectManager::propertiesChanged, this, &IwdStation::onPropertiesChanged);

    m_wasScanning = scanning();
    registerSignalAgent();
    refreshNetworks();
    updateNetworkConnectionState();
}

IwdStation::~IwdStation()
{
    // No D-Bus cleanup here on purpose: iwd drops our signal-level agent
    // automatically when the Station interface goes away or our bus connection
    // closes. Calling out through m_om during teardown would risk touching an
    // already-freed sibling object.
}

QString IwdStation::state() const
{
    return m_om->property(m_path, QString::fromLatin1(Iwd::IfaceStation), QStringLiteral("State")).toString();
}

bool IwdStation::scanning() const
{
    return m_om->property(m_path, QString::fromLatin1(Iwd::IfaceStation), QStringLiteral("Scanning")).toBool();
}

QString IwdStation::connectedNetworkPath() const
{
    return m_om->property(m_path, QString::fromLatin1(Iwd::IfaceStation),
                          QStringLiteral("ConnectedNetwork")).toString();
}

QString IwdStation::connectedNetworkName() const
{
    const QString netPath = connectedNetworkPath();
    if (netPath.isEmpty()) {
        return {};
    }
    return m_om->property(netPath, QString::fromLatin1(Iwd::IfaceNetwork), QStringLiteral("Name")).toString();
}

void IwdStation::setSignalLevel(int level)
{
    if (m_signalLevel == level) {
        return;
    }
    m_signalLevel = level;
    Q_EMIT signalLevelChanged();
}

void IwdStation::registerSignalAgent()
{
    QList<qint16> thresholds;
    for (short t : Iwd::SignalThresholds) {
        thresholds.append(t);
    }

    QDBusMessage call = QDBusMessage::createMethodCall(
        m_om->service(), m_path, QString::fromLatin1(Iwd::IfaceStation),
        QStringLiteral("RegisterSignalLevelAgent"));
    call << QVariant::fromValue(QDBusObjectPath(m_signalAgentPath))
         << QVariant::fromValue(thresholds);
    m_om->bus().asyncCall(call);
}

void IwdStation::scan()
{
    m_om->callMethod(m_path, QString::fromLatin1(Iwd::IfaceStation), QStringLiteral("Scan"),
                     {}, QStringLiteral("Scan"));
}

void IwdStation::disconnectStation()
{
    m_om->callMethod(m_path, QString::fromLatin1(Iwd::IfaceStation), QStringLiteral("Disconnect"),
                     {}, QStringLiteral("Disconnect"));
}

bool IwdStation::busy() const
{
    if (m_connectPending) {
        return true;
    }
    const QString s = state();
    return s == QLatin1String("connecting") || s == QLatin1String("disconnecting")
        || s == QLatin1String("roaming");
}

// iwd answers a Connect that arrives mid-attempt by aborting the in-flight
// association and immediately starting a new one. On iwlwifi that
// abort-and-retry can race the driver: the retry fails with status 1, the late
// event from the aborted attempt arrives ("Unexpected connection related
// event -- is another supplicant running?"), and iwd stays wedged until it is
// restarted. So never overlap: refuse new requests until the current one has
// settled. (Network.Connect only replies once the attempt has finished.)
void IwdStation::connectNetwork(const QString &networkPath)
{
    if (networkPath.isEmpty() || busy()) {
        return;
    }
    const QString name = m_om->property(networkPath, QString::fromLatin1(Iwd::IfaceNetwork),
                                        QStringLiteral("Name")).toString();
    trackConnect(m_om->callMethod(networkPath, QString::fromLatin1(Iwd::IfaceNetwork),
                                  QStringLiteral("Connect"), {},
                                  QStringLiteral("Connect to %1").arg(name)));
}

void IwdStation::connectHidden(const QString &ssid)
{
    if (ssid.isEmpty() || busy()) {
        return;
    }
    trackConnect(m_om->callMethod(m_path, QString::fromLatin1(Iwd::IfaceStation),
                                  QStringLiteral("ConnectHiddenNetwork"), {ssid},
                                  QStringLiteral("Connect to hidden network %1").arg(ssid)));
}

void IwdStation::trackConnect(QDBusPendingCallWatcher *watcher)
{
    m_connectPending = true;
    Q_EMIT changed();
    // Context object `this`: if the station goes away first (mode switch,
    // power off), Qt drops the connection and nothing touches freed memory.
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this] {
        m_connectPending = false;
        Q_EMIT changed();
    });
}

void IwdStation::refreshDiagnostics()
{
    // GetDiagnostics is only valid while connected, and the StationDiagnostic
    // interface only exists if the driver supports it.
    if (!connected() || !m_om->hasInterface(m_path, QString::fromLatin1(Iwd::IfaceStationDiagnostic))) {
        return;
    }

    QDBusMessage call = QDBusMessage::createMethodCall(
        m_om->service(), m_path, QString::fromLatin1(Iwd::IfaceStationDiagnostic),
        QStringLiteral("GetDiagnostics"));

    auto *watcher = new QDBusPendingCallWatcher(m_om->bus().asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        QDBusPendingReply<QVariantMap> reply = *w;
        if (reply.isError()) {
            return;
        }
        m_diagnostics = reply.value();
        Q_EMIT diagnosticsChanged();
    });
}

void IwdStation::updateNetworkConnectionState()
{
    m_networks->setConnectionState(connectedNetworkPath(), connecting());
}

void IwdStation::refreshNetworks()
{
    QDBusMessage call = QDBusMessage::createMethodCall(
        m_om->service(), m_path, QString::fromLatin1(Iwd::IfaceStation),
        QStringLiteral("GetOrderedNetworks"));

    auto *watcher = new QDBusPendingCallWatcher(m_om->bus().asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        // Reply is a(on): array of (object-path, int16 signal).
        QDBusMessage reply = w->reply();
        if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty()) {
            return;
        }

        QList<QPair<QString, int>> ordered;
        const QDBusArgument arg = reply.arguments().first().value<QDBusArgument>();
        arg.beginArray();
        while (!arg.atEnd()) {
            arg.beginStructure();
            QDBusObjectPath netPath;
            short signalStrength = 0;
            arg >> netPath >> signalStrength;
            arg.endStructure();
            ordered.append({netPath.path(), int(signalStrength)});
        }
        arg.endArray();

        m_networks->setNetworks(ordered);
        updateNetworkConnectionState();

        if (m_showHidden) {
            fetchHiddenNetworks();
        }
    });
}

void IwdStation::fetchHiddenNetworks()
{
    QDBusMessage call = QDBusMessage::createMethodCall(
        m_om->service(), m_path, QString::fromLatin1(Iwd::IfaceStation),
        QStringLiteral("GetHiddenAccessPoints"));

    auto *watcher = new QDBusPendingCallWatcher(m_om->bus().asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        QDBusMessage reply = w->reply();
        if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty()) {
            return;
        }
        // Reply is a(sns): (address, int16 signal, type).
        const QDBusArgument arg = reply.arguments().first().value<QDBusArgument>();
        arg.beginArray();
        while (!arg.atEnd()) {
            arg.beginStructure();
            QString address;
            short signalStrength = 0;
            QString type;
            arg >> address >> signalStrength >> type;
            arg.endStructure();
            m_networks->appendHidden(address, type, int(signalStrength));
        }
        arg.endArray();
    });
}

void IwdStation::setShowHidden(bool show)
{
    if (m_showHidden == show) {
        return;
    }
    m_showHidden = show;
    refreshNetworks();
}

void IwdStation::onScanFinished()
{
    refreshNetworks();
}

void IwdStation::onPropertiesChanged(const QString &path, const QString &iface,
                                     const QVariantMap &changedProps, const QStringList &invalidated)
{
    Q_UNUSED(invalidated)
    if (path != m_path || iface != QLatin1String(Iwd::IfaceStation)) {
        return;
    }

    const bool nowScanning = scanning();
    if (m_wasScanning && !nowScanning) {
        // A scan just finished — refresh the ordered list.
        onScanFinished();
    }
    m_wasScanning = nowScanning;

    if (changedProps.contains(QLatin1String("State")) ||
        changedProps.contains(QLatin1String("ConnectedNetwork"))) {
        updateNetworkConnectionState();
        if (state() == QLatin1String("disconnected")) {
            setSignalLevel(-1);
            if (!m_diagnostics.isEmpty()) {
                m_diagnostics.clear();
                Q_EMIT diagnosticsChanged();
            }
        }
    }

    Q_EMIT changed();
}
