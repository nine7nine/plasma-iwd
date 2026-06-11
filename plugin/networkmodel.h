/*
 *  plasma-iwd — list model of visible networks for one station.
 *  Copyright 2026 and contributors — GPL-3.0-or-later
 */

#pragma once

#include <QAbstractListModel>
#include <QList>
#include <QQmlEngine>
#include <QString>

class ObjectManager;

class NetworkModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ANONYMOUS
public:
    enum Roles {
        PathRole = Qt::UserRole + 1,
        NameRole,
        TypeRole,       // "open" | "psk" | "8021x" | "wep"
        SecuredRole,    // bool — anything other than "open"
        SignalRole,     // 0 (excellent) .. 4 (none)
        ConnectedRole,
        ConnectingRole,
        KnownRole,
        HiddenRole,
    };

    explicit NetworkModel(ObjectManager *om, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    // (path, signalStrength) pairs straight from Station.GetOrderedNetworks.
    void setNetworks(const QList<QPair<QString, int>> &ordered);
    void appendHidden(const QString &address, const QString &type, int signalStrength);
    void clear();

    // Station tells us which path is active and whether it is mid-connect.
    void setConnectionState(const QString &connectedPath, bool connecting);

    Q_INVOKABLE int count() const { return m_entries.size(); }
    Q_INVOKABLE void connectNetwork(int row);

private Q_SLOTS:
    void onPropertiesChanged(const QString &path, const QString &iface,
                             const QVariantMap &changed, const QStringList &invalidated);

private:
    struct Entry {
        QString path;
        QString name;     // for hidden entries we synthesise a label
        QString type;
        int signalStrength = -10000; // centi-dBm
        bool hidden = false;
    };

    static int levelFromStrength(int centiDbm);
    int indexOfPath(const QString &path) const;
    void refreshRow(int row);

    ObjectManager *m_om;
    QList<Entry> m_entries;
    QString m_connectedPath;
    bool m_connecting = false;
};
