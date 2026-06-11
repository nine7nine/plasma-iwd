/*
 *  plasma-iwd — top-level QML-facing controller.
 *  Copyright 2026 and contributors — GPL-3.0-or-later
 *
 *  Instantiated once by the plasmoid. Owns the ObjectManager cache, the auth
 *  and signal-level agents, the device list and the known-network model.
 */

#pragma once

#include <QList>
#include <QObject>
#include <QQmlEngine>
#include <QString>

#include "knownnetworkmodel.h"

class ObjectManager;
class IwdDevice;
class Agent;
class SignalLevelAgent;

class IwdManager : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(bool available READ available NOTIFY availableChanged)
    Q_PROPERTY(QList<QObject *> devices READ devices NOTIFY devicesChanged)
    Q_PROPERTY(KnownNetworkModel *knownNetworks READ knownNetworks CONSTANT)
    Q_PROPERTY(bool showHiddenNetworks READ showHiddenNetworks WRITE setShowHiddenNetworks NOTIFY showHiddenNetworksChanged)
public:
    explicit IwdManager(QObject *parent = nullptr);
    ~IwdManager() override;

    bool available() const;
    QList<QObject *> devices() const;
    KnownNetworkModel *knownNetworks() const { return m_knownNetworks; }
    ObjectManager *objectManager() const { return m_om; } // used by Agent
    bool showHiddenNetworks() const { return m_showHidden; }
    void setShowHiddenNetworks(bool show);

    // Called by Agent (not from QML).
    void onSecretRequested(quint64 id, const QString &ssid, const QString &networkPath,
                           int kind, const QString &knownUser);
    void onSecretCanceled(quint64 id);

    // Called from QML to answer an agent prompt. `password` is only used for the
    // UserAndPassword kind; for plain passphrases pass it empty / omit it.
    Q_INVOKABLE void submitSecret(qulonglong id, const QString &secret, const QString &password = {});
    Q_INVOKABLE void cancelSecret(qulonglong id);

Q_SIGNALS:
    void availableChanged();
    void devicesChanged();
    void showHiddenNetworksChanged();

    // kind: 0 Passphrase, 1 PrivateKey, 2 UserAndPassword, 3 Password(user known)
    void secretRequested(qulonglong id, const QString &ssid, const QString &networkPath,
                         int kind, const QString &knownUser);
    void secretCanceled(qulonglong id);

    // Transient user-facing message. error == true for failures.
    void notification(const QString &text, bool error);

private Q_SLOTS:
    void onAvailableChanged(bool available);
    void onInterfaceAdded(const QString &path, const QString &iface, const QVariantMap &props);
    void onInterfaceRemoved(const QString &path, const QString &iface);
    void onMethodFailed(const QString &context, const QString &message);
    void onSignalLevelChanged(const QString &devicePath, int level);

private:
    void registerAgents();
    void addDevice(const QString &path);
    void removeDevice(const QString &path);
    IwdDevice *deviceForPath(const QString &path) const;

    ObjectManager *m_om;
    Agent *m_agent;
    SignalLevelAgent *m_signalAgent;
    KnownNetworkModel *m_knownNetworks;
    QList<IwdDevice *> m_devices;
    bool m_showHidden = false;
    bool m_agentsRegistered = false;
};
