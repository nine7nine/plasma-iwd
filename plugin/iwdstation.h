/*
 *  plasma-iwd — wrapper around a net.connman.iwd.Station interface.
 *  Copyright 2026 and contributors — GPL-3.0-or-later
 */

#pragma once

#include <QObject>
#include <QQmlEngine>
#include <QString>
#include <QVariantMap>

#include "networkmodel.h"

class ObjectManager;
class QDBusPendingCallWatcher;

class IwdStation : public QObject
{
    Q_OBJECT
    QML_ANONYMOUS
    Q_PROPERTY(QString state READ state NOTIFY changed)
    Q_PROPERTY(bool scanning READ scanning NOTIFY changed)
    Q_PROPERTY(bool connected READ connected NOTIFY changed)
    Q_PROPERTY(bool connecting READ connecting NOTIFY changed)
    Q_PROPERTY(QString connectedNetworkName READ connectedNetworkName NOTIFY changed)
    // True while a connection attempt is in flight (ours or iwd's own). New
    // connect requests are refused until it settles — see connectNetwork().
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(int signalLevel READ signalLevel NOTIFY signalLevelChanged)
    Q_PROPERTY(NetworkModel *networks READ networks CONSTANT)
    // Live link diagnostics (RSSI, bitrate, band, 802.11 mode, cipher…), refreshed
    // on demand via refreshDiagnostics(). Empty when not connected / unsupported.
    Q_PROPERTY(QVariantMap diagnostics READ diagnostics NOTIFY diagnosticsChanged)
public:
    IwdStation(ObjectManager *om, const QString &path,
               const QString &signalAgentPath, QObject *parent = nullptr);
    ~IwdStation() override;

    QString path() const { return m_path; }

    QString state() const;
    bool scanning() const;
    bool connected() const { return state() == QLatin1String("connected"); }
    bool connecting() const { return state() == QLatin1String("connecting"); }
    QString connectedNetworkName() const;
    bool busy() const;
    int signalLevel() const { return m_signalLevel; }
    NetworkModel *networks() const { return m_networks; }
    QVariantMap diagnostics() const { return m_diagnostics; }

    void setSignalLevel(int level);
    void setShowHidden(bool show);

    Q_INVOKABLE void scan();
    Q_INVOKABLE void disconnectStation();
    Q_INVOKABLE void connectNetwork(const QString &networkPath);
    Q_INVOKABLE void connectHidden(const QString &ssid);
    Q_INVOKABLE void refreshDiagnostics();

Q_SIGNALS:
    void changed();
    void signalLevelChanged();
    void diagnosticsChanged();

private Q_SLOTS:
    void onPropertiesChanged(const QString &path, const QString &iface,
                             const QVariantMap &changed, const QStringList &invalidated);

private:
    QString connectedNetworkPath() const;
    void registerSignalAgent();
    void refreshNetworks();
    void fetchHiddenNetworks();
    void updateNetworkConnectionState();
    void onScanFinished();
    void trackConnect(QDBusPendingCallWatcher *watcher);

    ObjectManager *m_om;
    QString m_path;
    QString m_signalAgentPath;
    NetworkModel *m_networks;
    QVariantMap m_diagnostics;
    bool m_wasScanning = false;
    bool m_connectPending = false;
    bool m_showHidden = false;
    int m_signalLevel = -1;
};
