/*
 *  plasma-iwd — ObjectManager cache implementation.
 *  Copyright 2026 and contributors — GPL-3.0-or-later
 */

#include "objectmanager.h"
#include "iwdconstants.h"

#include <QDBusConnectionInterface>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QDebug>

ObjectManager::ObjectManager(const QString &service, const QString &managerPath, QObject *parent)
    : QObject(parent)
    , m_service(service)
    , m_managerPath(managerPath)
    , m_bus(QDBusConnection::systemBus())
{
    iwd_registerDBusTypes();

    m_watcher = new QDBusServiceWatcher(m_service, m_bus,
                                        QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(m_watcher, &QDBusServiceWatcher::serviceRegistered,
            this, &ObjectManager::onServiceRegistered);
    connect(m_watcher, &QDBusServiceWatcher::serviceUnregistered,
            this, &ObjectManager::onServiceUnregistered);

    // iwd may already be running when we start.
    if (m_bus.interface() && m_bus.interface()->isServiceRegistered(m_service)) {
        bringUp();
    }
}

void ObjectManager::onServiceRegistered()
{
    bringUp();
}

void ObjectManager::onServiceUnregistered()
{
    tearDown();
}

void ObjectManager::bringUp()
{
    if (m_available) {
        return;
    }

    // Subscribe before fetching, so nothing slips through the gap.
    m_bus.connect(m_service, m_managerPath, QLatin1String(Iwd::IfaceObjectManager), QStringLiteral("InterfacesAdded"),
                  this, SLOT(onInterfacesAdded(QDBusObjectPath, InterfaceMap)));
    m_bus.connect(m_service, m_managerPath, QLatin1String(Iwd::IfaceObjectManager), QStringLiteral("InterfacesRemoved"),
                  this, SLOT(onInterfacesRemoved(QDBusObjectPath, QStringList)));
    // Empty object path == match PropertiesChanged on every object of the service.
    m_bus.connect(m_service, QString(), QLatin1String(Iwd::IfaceProperties), QStringLiteral("PropertiesChanged"),
                  this, SLOT(onPropertiesChanged(QString, QVariantMap, QStringList, QDBusMessage)));

    QDBusMessage call = QDBusMessage::createMethodCall(
        m_service, m_managerPath, QLatin1String(Iwd::IfaceObjectManager), QStringLiteral("GetManagedObjects"));

    auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        QDBusPendingReply<ManagedObjectMap> reply = *w;
        if (reply.isError()) {
            qWarning() << "plasma-iwd: GetManagedObjects failed:" << reply.error().message();
            return;
        }

        const ManagedObjectMap objects = reply.value();
        m_available = true;
        Q_EMIT availableChanged(true);

        for (auto it = objects.constBegin(); it != objects.constEnd(); ++it) {
            ingest(it.key().path(), it.value());
        }
    });
}

void ObjectManager::tearDown()
{
    if (!m_available) {
        return;
    }
    m_available = false;

    m_bus.disconnect(m_service, m_managerPath, QLatin1String(Iwd::IfaceObjectManager), QStringLiteral("InterfacesAdded"),
                     this, SLOT(onInterfacesAdded(QDBusObjectPath, InterfaceMap)));
    m_bus.disconnect(m_service, m_managerPath, QLatin1String(Iwd::IfaceObjectManager), QStringLiteral("InterfacesRemoved"),
                     this, SLOT(onInterfacesRemoved(QDBusObjectPath, QStringList)));
    m_bus.disconnect(m_service, QString(), QLatin1String(Iwd::IfaceProperties), QStringLiteral("PropertiesChanged"),
                     this, SLOT(onPropertiesChanged(QString, QVariantMap, QStringList, QDBusMessage)));

    // Announce removal of everything, leaves-first is not required by consumers
    // because they tear down their whole tree on availableChanged(false) anyway.
    const auto objects = m_objects;
    m_objects.clear();
    for (auto it = objects.constBegin(); it != objects.constEnd(); ++it) {
        const QStringList ifaces = it.value().keys();
        for (const QString &iface : ifaces) {
            Q_EMIT interfaceRemoved(it.key(), iface);
        }
    }

    Q_EMIT availableChanged(false);
}

// iwd exposes object-path ('o') properties (Station.ConnectedNetwork,
// Network.KnownNetwork, Device.Adapter, …) as QDBusObjectPath. QVariant::toString()
// returns empty for those, so we flatten them to plain path strings on the way in.
// Every consumer can then read them with a simple .toString().
static void normalizePaths(QVariantMap &props)
{
    static const int objectPathType = qMetaTypeId<QDBusObjectPath>();
    for (auto it = props.begin(); it != props.end(); ++it) {
        if (it.value().typeId() == objectPathType) {
            it.value() = it.value().value<QDBusObjectPath>().path();
        }
    }
}

void ObjectManager::ingest(const QString &path, const InterfaceMap &interfaces)
{
    for (auto it = interfaces.constBegin(); it != interfaces.constEnd(); ++it) {
        QVariantMap props = it.value();
        normalizePaths(props);
        m_objects[path].insert(it.key(), props);
        Q_EMIT interfaceAdded(path, it.key(), props);
    }
}

void ObjectManager::onInterfacesAdded(const QDBusObjectPath &path, const InterfaceMap &interfaces)
{
    ingest(path.path(), interfaces);
}

void ObjectManager::onInterfacesRemoved(const QDBusObjectPath &path, const QStringList &interfaces)
{
    auto objIt = m_objects.find(path.path());
    for (const QString &iface : interfaces) {
        if (objIt != m_objects.end()) {
            objIt->remove(iface);
        }
        Q_EMIT interfaceRemoved(path.path(), iface);
    }
    if (objIt != m_objects.end() && objIt->isEmpty()) {
        m_objects.erase(objIt);
    }
}

void ObjectManager::onPropertiesChanged(const QString &iface, const QVariantMap &changed,
                                        const QStringList &invalidated, const QDBusMessage &message)
{
    const QString path = message.path();
    auto objIt = m_objects.find(path);
    if (objIt == m_objects.end() || !objIt->contains(iface)) {
        // We don't track this object/interface; nothing to update.
        return;
    }

    QVariantMap normalized = changed;
    normalizePaths(normalized);

    QVariantMap &props = (*objIt)[iface];
    for (auto it = normalized.constBegin(); it != normalized.constEnd(); ++it) {
        props.insert(it.key(), it.value());
    }
    for (const QString &name : invalidated) {
        props.remove(name);
    }

    Q_EMIT propertiesChanged(path, iface, normalized, invalidated);
}

bool ObjectManager::hasInterface(const QString &path, const QString &iface) const
{
    auto it = m_objects.constFind(path);
    return it != m_objects.constEnd() && it->contains(iface);
}

QVariantMap ObjectManager::properties(const QString &path, const QString &iface) const
{
    auto it = m_objects.constFind(path);
    if (it == m_objects.constEnd()) {
        return {};
    }
    return it->value(iface);
}

QVariant ObjectManager::property(const QString &path, const QString &iface, const QString &name) const
{
    auto it = m_objects.constFind(path);
    if (it == m_objects.constEnd()) {
        return {};
    }
    return it->value(iface).value(name);
}

QStringList ObjectManager::pathsWithInterface(const QString &iface) const
{
    QStringList out;
    for (auto it = m_objects.constBegin(); it != m_objects.constEnd(); ++it) {
        if (it->contains(iface)) {
            out.append(it.key());
        }
    }
    return out;
}

void ObjectManager::setProperty(const QString &path, const QString &iface,
                                const QString &name, const QVariant &value)
{
    // Avoid an echo round-trip if the cached value already matches.
    if (property(path, iface, name) == value) {
        return;
    }

    QDBusMessage call = QDBusMessage::createMethodCall(
        m_service, path, QLatin1String(Iwd::IfaceProperties), QStringLiteral("Set"));
    call << iface << name << QVariant::fromValue(QDBusVariant(value));

    auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(call), this);
    const QString context = QStringLiteral("Set %1.%2").arg(iface, name);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, context](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        QDBusPendingReply<> reply = *w;
        if (reply.isError()) {
            Q_EMIT methodFailed(context, reply.error().message());
        }
    });
}

QDBusPendingCallWatcher *ObjectManager::callMethod(const QString &path, const QString &iface,
                                                   const QString &method, const QVariantList &args,
                                                   const QString &errorContext)
{
    QDBusMessage call = QDBusMessage::createMethodCall(m_service, path, iface, method);
    call.setArguments(args);

    auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(call), this);
    const QString context = errorContext;
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, context](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        QDBusPendingReply<> reply = *w;
        if (reply.isError()) {
            Q_EMIT methodFailed(context, reply.error().message());
        }
    });
    return watcher;
}
