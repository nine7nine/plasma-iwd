/*
 *  plasma-iwd — top-level controller implementation.
 *  Copyright 2026 and contributors — GPL-3.0-or-later
 */

#include "iwdmanager.h"
#include "agent.h"
#include "iwdconstants.h"
#include "iwddevice.h"
#include "iwdstation.h"
#include "objectmanager.h"
#include "signallevelagent.h"

#include <QDBusObjectPath>

IwdManager::IwdManager(QObject *parent)
    : QObject(parent)
    , m_om(new ObjectManager(QString::fromLatin1(Iwd::Service),
                             QString::fromLatin1(Iwd::ObjectManagerPath), this))
    , m_agent(new Agent(this))
    , m_signalAgent(new SignalLevelAgent(this))
    , m_knownNetworks(new KnownNetworkModel(m_om, this))
{
    connect(m_om, &ObjectManager::availableChanged, this, &IwdManager::onAvailableChanged);
    connect(m_om, &ObjectManager::interfaceAdded, this, &IwdManager::onInterfaceAdded);
    connect(m_om, &ObjectManager::interfaceRemoved, this, &IwdManager::onInterfaceRemoved);
    connect(m_om, &ObjectManager::methodFailed, this, &IwdManager::onMethodFailed);
    connect(m_signalAgent, &SignalLevelAgent::levelChanged, this, &IwdManager::onSignalLevelChanged);

    // Register our exported objects on the bus up front; (re)register with iwd's
    // AgentManager each time the service comes up.
    m_agent->registerOnBus();
    m_signalAgent->registerOnBus();

    if (m_om->available()) {
        onAvailableChanged(true);
    }
}

IwdManager::~IwdManager()
{
    if (m_om->available()) {
        m_om->callMethod(QString::fromLatin1(Iwd::AgentManagerPath),
                         QString::fromLatin1(Iwd::IfaceAgentManager),
                         QStringLiteral("UnregisterAgent"),
                         {QVariant::fromValue(QDBusObjectPath(QString::fromLatin1(Iwd::AgentPath)))});
    }
}

bool IwdManager::available() const
{
    return m_om->available();
}

QList<QObject *> IwdManager::devices() const
{
    QList<QObject *> out;
    out.reserve(m_devices.size());
    for (IwdDevice *d : m_devices) {
        out.append(d);
    }
    return out;
}

void IwdManager::setShowHiddenNetworks(bool show)
{
    if (m_showHidden == show) {
        return;
    }
    m_showHidden = show;
    for (IwdDevice *d : m_devices) {
        d->setShowHidden(show);
    }
    Q_EMIT showHiddenNetworksChanged();
}

void IwdManager::registerAgents()
{
    // Tell iwd to use our auth agent. The signal-level agents are registered
    // per-station inside IwdStation.
    m_om->callMethod(QString::fromLatin1(Iwd::AgentManagerPath),
                     QString::fromLatin1(Iwd::IfaceAgentManager),
                     QStringLiteral("RegisterAgent"),
                     {QVariant::fromValue(QDBusObjectPath(QString::fromLatin1(Iwd::AgentPath)))},
                     QStringLiteral("Register auth agent"));
}

void IwdManager::onAvailableChanged(bool available)
{
    if (available) {
        registerAgents();
        // Pick up devices that were present in the initial GetManagedObjects dump.
        const QStringList paths = m_om->pathsWithInterface(QString::fromLatin1(Iwd::IfaceDevice));
        for (const QString &path : paths) {
            addDevice(path);
        }
    } else {
        // iwd vanished — tear down the whole device tree.
        const auto devices = m_devices;
        m_devices.clear();
        for (IwdDevice *d : devices) {
            d->deleteLater();
        }
        Q_EMIT devicesChanged();
    }
    Q_EMIT availableChanged();
}

void IwdManager::addDevice(const QString &path)
{
    if (deviceForPath(path)) {
        return;
    }
    auto *device = new IwdDevice(m_om, path, m_signalAgent->path(), this);
    device->setShowHidden(m_showHidden);
    m_devices.append(device);
    Q_EMIT devicesChanged();
}

void IwdManager::removeDevice(const QString &path)
{
    for (int i = 0; i < m_devices.size(); ++i) {
        if (m_devices.at(i)->path() == path) {
            IwdDevice *d = m_devices.takeAt(i);
            d->deleteLater();
            Q_EMIT devicesChanged();
            return;
        }
    }
}

IwdDevice *IwdManager::deviceForPath(const QString &path) const
{
    for (IwdDevice *d : m_devices) {
        if (d->path() == path) {
            return d;
        }
    }
    return nullptr;
}

void IwdManager::onInterfaceAdded(const QString &path, const QString &iface, const QVariantMap &props)
{
    Q_UNUSED(props)
    if (iface == QLatin1String(Iwd::IfaceDevice)) {
        addDevice(path);
    }
}

void IwdManager::onInterfaceRemoved(const QString &path, const QString &iface)
{
    if (iface == QLatin1String(Iwd::IfaceDevice)) {
        removeDevice(path);
    }
}

void IwdManager::onMethodFailed(const QString &context, const QString &message)
{
    // Strip the D-Bus error-name prefix iwd uses, leaving a readable tail.
    QString detail = message;
    const int dot = detail.lastIndexOf(QLatin1Char(':'));
    Q_UNUSED(dot)
    Q_EMIT notification(context.isEmpty() ? detail : QStringLiteral("%1: %2").arg(context, detail), true);
}

void IwdManager::onSignalLevelChanged(const QString &devicePath, int level)
{
    IwdDevice *d = deviceForPath(devicePath);
    if (d && d->station()) {
        d->station()->setSignalLevel(level);
    }
}

void IwdManager::onSecretRequested(quint64 id, const QString &ssid, const QString &networkPath,
                                   int kind, const QString &knownUser)
{
    Q_EMIT secretRequested(id, ssid, networkPath, kind, knownUser);
}

void IwdManager::onSecretCanceled(quint64 id)
{
    Q_EMIT secretCanceled(id);
}

void IwdManager::submitSecret(qulonglong id, const QString &secret, const QString &password)
{
    m_agent->respond(id, secret, password);
}

void IwdManager::cancelSecret(qulonglong id)
{
    m_agent->dismiss(id);
}
