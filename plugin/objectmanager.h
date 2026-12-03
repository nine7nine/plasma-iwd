/*
 *  plasma-iwd — cached view of an org.freedesktop.DBus.ObjectManager tree.
 *  Copyright 2026 and contributors — GPL-3.0-or-later
 *
 *  This is the central robustness layer. iwgtk read D-Bus properties directly
 *  from GDBusProxy caches and dereferenced the result without a NULL check,
 *  which crashed whenever a property had not been cached yet or an object
 *  vanished mid-flight. Here every object/interface/property lives in an
 *  in-memory cache that is kept current from InterfacesAdded / InterfacesRemoved
 *  / PropertiesChanged. Property reads therefore always return a (possibly
 *  invalid) QVariant and can never dereference freed memory.
 */

#pragma once

#include <QDBusConnection>
#include <QDBusMessage>
#include <QHash>
#include <QObject>
#include <QStringList>
#include <QVariantMap>

#include "dbustypes.h"

class QDBusPendingCallWatcher;
class QDBusServiceWatcher;

class ObjectManager : public QObject
{
    Q_OBJECT
public:
    ObjectManager(const QString &service, const QString &managerPath, QObject *parent = nullptr);

    bool available() const { return m_available; }
    QDBusConnection bus() const { return m_bus; }
    QString service() const { return m_service; }

    // Cache lookups — none of these ever crash on missing data.
    bool hasInterface(const QString &path, const QString &iface) const;
    QVariantMap properties(const QString &path, const QString &iface) const;
    QVariant property(const QString &path, const QString &iface, const QString &name) const;
    QStringList pathsWithInterface(const QString &iface) const;

    // Convenience async setter for org.freedesktop.DBus.Properties.Set.
    void setProperty(const QString &path, const QString &iface,
                     const QString &name, const QVariant &value);

    // Async method call with optional human-readable failure context. Failures
    // are reported via methodFailed(); callers that need to know when the call
    // completes can connect to the returned watcher's finished() signal.
    QDBusPendingCallWatcher *callMethod(const QString &path, const QString &iface, const QString &method,
                    const QVariantList &args = {}, const QString &errorContext = {});

Q_SIGNALS:
    void availableChanged(bool available);
    void interfaceAdded(const QString &path, const QString &iface, const QVariantMap &props);
    void interfaceRemoved(const QString &path, const QString &iface);
    void propertiesChanged(const QString &path, const QString &iface,
                           const QVariantMap &changed, const QStringList &invalidated);
    // Emitted when a method call started via callMethod() fails.
    void methodFailed(const QString &errorContext, const QString &errorMessage);

private Q_SLOTS:
    void onServiceRegistered();
    void onServiceUnregistered();
    void onInterfacesAdded(const QDBusObjectPath &path, const InterfaceMap &interfaces);
    void onInterfacesRemoved(const QDBusObjectPath &path, const QStringList &interfaces);
    void onPropertiesChanged(const QString &iface, const QVariantMap &changed,
                             const QStringList &invalidated, const QDBusMessage &message);

private:
    void bringUp();
    void tearDown();
    void ingest(const QString &path, const InterfaceMap &interfaces);

    QString m_service;
    QString m_managerPath;
    QDBusConnection m_bus;
    QDBusServiceWatcher *m_watcher = nullptr;
    bool m_available = false;

    // path -> (interface -> properties)
    QHash<QString, QHash<QString, QVariantMap>> m_objects;
};
