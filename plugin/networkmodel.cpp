/*
 *  plasma-iwd — network list model implementation.
 *  Copyright 2026 and contributors — GPL-3.0-or-later
 */

#include "networkmodel.h"
#include "iwdconstants.h"
#include "objectmanager.h"

NetworkModel::NetworkModel(ObjectManager *om, QObject *parent)
    : QAbstractListModel(parent)
    , m_om(om)
{
    connect(m_om, &ObjectManager::propertiesChanged, this, &NetworkModel::onPropertiesChanged);
}

int NetworkModel::levelFromStrength(int centiDbm)
{
    for (int i = 0; i < Iwd::SignalLevels - 1; ++i) {
        if (centiDbm > 100 * Iwd::SignalThresholds[i]) {
            return i;
        }
    }
    return Iwd::SignalLevels - 1;
}

int NetworkModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_entries.size();
}

QHash<int, QByteArray> NetworkModel::roleNames() const
{
    return {
        {PathRole, "path"},
        {NameRole, "name"},
        {TypeRole, "securityType"},
        {SecuredRole, "secured"},
        {SignalRole, "signalLevel"},
        {ConnectedRole, "connected"},
        {ConnectingRole, "connecting"},
        {KnownRole, "known"},
        {HiddenRole, "hidden"},
    };
}

QVariant NetworkModel::data(const QModelIndex &index, int role) const
{
    if (index.row() < 0 || index.row() >= m_entries.size()) {
        return {};
    }
    const Entry &e = m_entries.at(index.row());

    // Live fields come from the property cache so they are always current.
    const QString name = e.hidden
        ? e.name
        : m_om->property(e.path, QString::fromLatin1(Iwd::IfaceNetwork), QStringLiteral("Name")).toString();
    const QString type = e.hidden
        ? e.type
        : m_om->property(e.path, QString::fromLatin1(Iwd::IfaceNetwork), QStringLiteral("Type")).toString();

    switch (role) {
    case PathRole:
        return e.path;
    case NameRole:
        return name.isEmpty() ? QStringLiteral("<hidden>") : name;
    case TypeRole:
        return type;
    case SecuredRole:
        return type != QLatin1String("open");
    case SignalRole:
        return levelFromStrength(e.signalStrength);
    case ConnectedRole:
        return !e.path.isEmpty() && e.path == m_connectedPath && !m_connecting;
    case ConnectingRole:
        return !e.path.isEmpty() && e.path == m_connectedPath && m_connecting;
    case KnownRole:
        return !e.hidden && !m_om->property(e.path, QString::fromLatin1(Iwd::IfaceNetwork),
                                            QStringLiteral("KnownNetwork")).toString().isEmpty();
    case HiddenRole:
        return e.hidden;
    }
    return {};
}

void NetworkModel::setNetworks(const QList<QPair<QString, int>> &ordered)
{
    beginResetModel();
    m_entries.clear();
    for (const auto &pair : ordered) {
        Entry e;
        e.path = pair.first;
        e.signalStrength = pair.second;
        m_entries.append(e);
    }
    endResetModel();
}

void NetworkModel::appendHidden(const QString &address, const QString &type, int signalStrength)
{
    beginInsertRows({}, m_entries.size(), m_entries.size());
    Entry e;
    e.hidden = true;
    e.name = address; // BSSID-ish label for an otherwise nameless hidden AP
    e.type = type;
    e.signalStrength = signalStrength;
    m_entries.append(e);
    endInsertRows();
}

void NetworkModel::clear()
{
    if (m_entries.isEmpty()) {
        return;
    }
    beginResetModel();
    m_entries.clear();
    endResetModel();
}

void NetworkModel::setConnectionState(const QString &connectedPath, bool connecting)
{
    if (m_connectedPath == connectedPath && m_connecting == connecting) {
        return;
    }

    const QString oldPath = m_connectedPath;
    m_connectedPath = connectedPath;
    m_connecting = connecting;

    // Refresh the rows whose connected/connecting state may have flipped.
    refreshRow(indexOfPath(oldPath));
    refreshRow(indexOfPath(connectedPath));
}

int NetworkModel::indexOfPath(const QString &path) const
{
    if (path.isEmpty()) {
        return -1;
    }
    for (int i = 0; i < m_entries.size(); ++i) {
        if (m_entries.at(i).path == path) {
            return i;
        }
    }
    return -1;
}

void NetworkModel::refreshRow(int row)
{
    if (row < 0 || row >= m_entries.size()) {
        return;
    }
    const QModelIndex idx = index(row);
    Q_EMIT dataChanged(idx, idx);
}

void NetworkModel::connectNetwork(int row)
{
    if (row < 0 || row >= m_entries.size()) {
        return;
    }
    const Entry &e = m_entries.at(row);
    if (e.hidden || e.path.isEmpty()) {
        return;
    }
    const QString name = m_om->property(e.path, QString::fromLatin1(Iwd::IfaceNetwork),
                                        QStringLiteral("Name")).toString();
    m_om->callMethod(e.path, QString::fromLatin1(Iwd::IfaceNetwork), QStringLiteral("Connect"),
                     {}, QStringLiteral("Connect to %1").arg(name));
}

void NetworkModel::onPropertiesChanged(const QString &path, const QString &iface,
                                       const QVariantMap &changed, const QStringList &invalidated)
{
    Q_UNUSED(changed)
    Q_UNUSED(invalidated)
    if (iface != QLatin1String(Iwd::IfaceNetwork)) {
        return;
    }
    refreshRow(indexOfPath(path));
}
