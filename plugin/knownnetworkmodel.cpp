/*
 *  plasma-iwd — known-network list model implementation.
 *  Copyright 2026 and contributors — GPL-3.0-or-later
 */

#include "knownnetworkmodel.h"
#include "iwdconstants.h"
#include "objectmanager.h"

#include <QDateTime>
#include <QLocale>

KnownNetworkModel::KnownNetworkModel(ObjectManager *om, QObject *parent)
    : QAbstractListModel(parent)
    , m_om(om)
{
    connect(m_om, &ObjectManager::interfaceAdded, this, &KnownNetworkModel::onInterfaceAdded);
    connect(m_om, &ObjectManager::interfaceRemoved, this, &KnownNetworkModel::onInterfaceRemoved);
    connect(m_om, &ObjectManager::propertiesChanged, this, &KnownNetworkModel::onPropertiesChanged);
    connect(m_om, &ObjectManager::availableChanged, this, &KnownNetworkModel::onAvailableChanged);
    rebuild();
}

void KnownNetworkModel::rebuild()
{
    beginResetModel();
    m_paths = m_om->pathsWithInterface(QString::fromLatin1(Iwd::IfaceKnownNetwork));
    m_paths.sort();
    endResetModel();
}

void KnownNetworkModel::onAvailableChanged(bool available)
{
    Q_UNUSED(available)
    rebuild();
}

int KnownNetworkModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_paths.size();
}

QHash<int, QByteArray> KnownNetworkModel::roleNames() const
{
    return {
        {PathRole, "path"},
        {NameRole, "name"},
        {TypeRole, "securityType"},
        {SecuredRole, "secured"},
        {HiddenRole, "hidden"},
        {AutoConnectRole, "autoConnect"},
        {LastConnectedRole, "lastConnected"},
    };
}

QVariant KnownNetworkModel::data(const QModelIndex &index, int role) const
{
    if (index.row() < 0 || index.row() >= m_paths.size()) {
        return {};
    }
    const QString path = m_paths.at(index.row());
    const QString iface = QString::fromLatin1(Iwd::IfaceKnownNetwork);

    switch (role) {
    case PathRole:
        return path;
    case NameRole:
        return m_om->property(path, iface, QStringLiteral("Name")).toString();
    case TypeRole:
        return m_om->property(path, iface, QStringLiteral("Type")).toString();
    case SecuredRole:
        return m_om->property(path, iface, QStringLiteral("Type")).toString() != QLatin1String("open");
    case HiddenRole:
        return m_om->property(path, iface, QStringLiteral("Hidden")).toBool();
    case AutoConnectRole:
        return m_om->property(path, iface, QStringLiteral("AutoConnect")).toBool();
    case LastConnectedRole: {
        const QString raw = m_om->property(path, iface, QStringLiteral("LastConnectedTime")).toString();
        if (raw.isEmpty()) {
            return QString();
        }
        const QDateTime dt = QDateTime::fromString(raw, Qt::ISODate);
        if (!dt.isValid()) {
            return QString();
        }
        return QLocale().toString(dt.toLocalTime(), QLocale::ShortFormat);
    }
    }
    return {};
}

int KnownNetworkModel::indexOfPath(const QString &path) const
{
    return m_paths.indexOf(path);
}

void KnownNetworkModel::onInterfaceAdded(const QString &path, const QString &iface, const QVariantMap &props)
{
    Q_UNUSED(props)
    if (iface != QLatin1String(Iwd::IfaceKnownNetwork) || m_paths.contains(path)) {
        return;
    }
    // Keep the list sorted by path for stable ordering.
    int row = 0;
    while (row < m_paths.size() && m_paths.at(row) < path) {
        ++row;
    }
    beginInsertRows({}, row, row);
    m_paths.insert(row, path);
    endInsertRows();
}

void KnownNetworkModel::onInterfaceRemoved(const QString &path, const QString &iface)
{
    if (iface != QLatin1String(Iwd::IfaceKnownNetwork)) {
        return;
    }
    const int row = indexOfPath(path);
    if (row < 0) {
        return;
    }
    beginRemoveRows({}, row, row);
    m_paths.removeAt(row);
    endRemoveRows();
}

void KnownNetworkModel::onPropertiesChanged(const QString &path, const QString &iface,
                                            const QVariantMap &changed, const QStringList &invalidated)
{
    Q_UNUSED(changed)
    Q_UNUSED(invalidated)
    if (iface != QLatin1String(Iwd::IfaceKnownNetwork)) {
        return;
    }
    const int row = indexOfPath(path);
    if (row < 0) {
        return;
    }
    const QModelIndex idx = index(row);
    Q_EMIT dataChanged(idx, idx);
}

void KnownNetworkModel::forget(int row)
{
    if (row < 0 || row >= m_paths.size()) {
        return;
    }
    const QString path = m_paths.at(row);
    const QString name = m_om->property(path, QString::fromLatin1(Iwd::IfaceKnownNetwork),
                                        QStringLiteral("Name")).toString();
    m_om->callMethod(path, QString::fromLatin1(Iwd::IfaceKnownNetwork), QStringLiteral("Forget"),
                     {}, QStringLiteral("Forget %1").arg(name));
}

void KnownNetworkModel::setAutoConnect(int row, bool enabled)
{
    if (row < 0 || row >= m_paths.size()) {
        return;
    }
    m_om->setProperty(m_paths.at(row), QString::fromLatin1(Iwd::IfaceKnownNetwork),
                      QStringLiteral("AutoConnect"), enabled);
}
