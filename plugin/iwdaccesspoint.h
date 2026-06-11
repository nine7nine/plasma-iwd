/*
 *  plasma-iwd — wrapper around a net.connman.iwd.AccessPoint interface.
 *  Copyright 2026 and contributors — GPL-3.0-or-later
 */

#pragma once

#include <QObject>
#include <QQmlEngine>
#include <QString>

class ObjectManager;

class IwdAccessPoint : public QObject
{
    Q_OBJECT
    QML_ANONYMOUS
    Q_PROPERTY(bool started READ started NOTIFY changed)
    Q_PROPERTY(QString name READ name NOTIFY changed)
    Q_PROPERTY(QString frequency READ frequency NOTIFY changed)
public:
    IwdAccessPoint(ObjectManager *om, const QString &path, QObject *parent = nullptr);

    QString path() const { return m_path; }
    bool started() const;
    QString name() const;
    QString frequency() const;

    Q_INVOKABLE void start(const QString &ssid, const QString &passphrase);
    Q_INVOKABLE void stop();

Q_SIGNALS:
    void changed();

private Q_SLOTS:
    void onPropertiesChanged(const QString &path, const QString &iface,
                             const QVariantMap &changed, const QStringList &invalidated);

private:
    ObjectManager *m_om;
    QString m_path;
};
