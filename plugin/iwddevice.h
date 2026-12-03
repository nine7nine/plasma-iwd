/*
 *  plasma-iwd — wrapper around a net.connman.iwd.Device (+ its Adapter and the
 *  mode-specific Station / AccessPoint interfaces that share the object path).
 *  Copyright 2026 and contributors — GPL-3.0-or-later
 */

#pragma once

#include <QObject>
#include <QQmlEngine>
#include <QString>
#include <QStringList>
#include <QVariantMap>

#include "iwdaccesspoint.h"
#include "iwddpp.h"
#include "iwdstation.h"

class ObjectManager;

class IwdDevice : public QObject
{
    Q_OBJECT
    QML_ANONYMOUS
    Q_PROPERTY(QString name READ name NOTIFY deviceChanged)
    Q_PROPERTY(QString address READ address NOTIFY deviceChanged)
    Q_PROPERTY(QString mode READ mode NOTIFY deviceChanged)
    Q_PROPERTY(bool powered READ powered NOTIFY deviceChanged)
    Q_PROPERTY(QStringList supportedModes READ supportedModes NOTIFY adapterChanged)

    Q_PROPERTY(QString adapterName READ adapterName NOTIFY adapterChanged)
    Q_PROPERTY(QString adapterModel READ adapterModel NOTIFY adapterChanged)
    Q_PROPERTY(QString adapterVendor READ adapterVendor NOTIFY adapterChanged)
    Q_PROPERTY(bool adapterPowered READ adapterPowered NOTIFY adapterChanged)

    Q_PROPERTY(IwdStation *station READ station NOTIFY interfacesChanged)
    Q_PROPERTY(IwdAccessPoint *accessPoint READ accessPoint NOTIFY interfacesChanged)
    Q_PROPERTY(IwdDpp *dpp READ dpp NOTIFY interfacesChanged)
    Q_PROPERTY(bool canDiagnose READ canDiagnose NOTIFY interfacesChanged)
    // System network config (IP/gateway/DNS). iwd does not manage addressing, so
    // this is read from the kernel/resolv.conf, refreshed via refreshNetworkConfig().
    Q_PROPERTY(QVariantMap networkConfig READ networkConfig NOTIFY networkConfigChanged)
    // NetworkManager (wifi.backend=iwd) also drives iwd for this interface. Two
    // controllers race each other on every network switch, so the UI warns.
    Q_PROPERTY(bool managedByNetworkManager READ managedByNetworkManager NOTIFY networkManagerChanged)
public:
    IwdDevice(ObjectManager *om, const QString &path,
              const QString &signalAgentPath, QObject *parent = nullptr);

    QString path() const { return m_path; }

    QString name() const;
    QString address() const;
    QString mode() const;
    bool powered() const;
    QStringList supportedModes() const;

    QString adapterPath() const;
    QString adapterName() const;
    QString adapterModel() const;
    QString adapterVendor() const;
    bool adapterPowered() const;

    IwdStation *station() const { return m_station; }
    IwdAccessPoint *accessPoint() const { return m_accessPoint; }
    IwdDpp *dpp() const { return m_dpp; }
    bool canDiagnose() const;
    QVariantMap networkConfig() const { return m_networkConfig; }
    bool managedByNetworkManager() const { return m_nmManaged; }

    void setShowHidden(bool show);

    Q_INVOKABLE void setPowered(bool powered);
    Q_INVOKABLE void setAdapterPowered(bool powered);
    Q_INVOKABLE void setMode(const QString &mode);
    Q_INVOKABLE void requestDiagnostics();
    Q_INVOKABLE void refreshNetworkConfig();
    Q_INVOKABLE void refreshNetworkManagerState();

Q_SIGNALS:
    void deviceChanged();
    void adapterChanged();
    void interfacesChanged();
    void diagnosticsReady(const QVariantMap &data);
    void networkConfigChanged();
    void networkManagerChanged();

private Q_SLOTS:
    void onInterfaceAdded(const QString &path, const QString &iface, const QVariantMap &props);
    void onInterfaceRemoved(const QString &path, const QString &iface);
    void onPropertiesChanged(const QString &path, const QString &iface,
                             const QVariantMap &changed, const QStringList &invalidated);

private:
    void syncSubInterfaces();
    void setNmManaged(bool managed);

    ObjectManager *m_om;
    QString m_path;
    QString m_signalAgentPath;
    bool m_showHidden = false;
    QVariantMap m_networkConfig;
    bool m_nmManaged = false;

    IwdStation *m_station = nullptr;
    IwdAccessPoint *m_accessPoint = nullptr;
    IwdDpp *m_dpp = nullptr;
};
