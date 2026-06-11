/*
 *  plasma-iwd — list model of iwd KnownNetwork objects.
 *  Copyright 2026 and contributors — GPL-3.0-or-later
 */

#pragma once

#include <QAbstractListModel>
#include <QQmlEngine>
#include <QString>
#include <QStringList>

class ObjectManager;

class KnownNetworkModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ANONYMOUS
public:
    enum Roles {
        PathRole = Qt::UserRole + 1,
        NameRole,
        TypeRole,
        SecuredRole,
        HiddenRole,
        AutoConnectRole,
        LastConnectedRole,   // friendly localised string, "" if never
    };

    explicit KnownNetworkModel(ObjectManager *om, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE int count() const { return m_paths.size(); }
    Q_INVOKABLE void forget(int row);
    Q_INVOKABLE void setAutoConnect(int row, bool enabled);

private Q_SLOTS:
    void onInterfaceAdded(const QString &path, const QString &iface, const QVariantMap &props);
    void onInterfaceRemoved(const QString &path, const QString &iface);
    void onPropertiesChanged(const QString &path, const QString &iface,
                             const QVariantMap &changed, const QStringList &invalidated);
    void onAvailableChanged(bool available);

private:
    void rebuild();
    int indexOfPath(const QString &path) const;

    ObjectManager *m_om;
    QStringList m_paths;
};
