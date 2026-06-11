/*
 *  plasma-iwd — wrapper around net.connman.iwd.DeviceProvisioning (DPP /
 *  Wi-Fi Easy Connect).
 *  Copyright 2026 and contributors — GPL-3.0-or-later
 *
 *  Enrollee:     this device wants credentials — show its URI as a QR for a
 *                configurator (router/phone) to scan and onboard it.
 *  Configurator: this device shares the network it is on — an enrollee scans
 *                the URI to join. Requires being connected.
 *  iwd exposes Started/Role/URI as change-emitting properties, so we just mirror
 *  the cache; URI is populated once a session starts.
 */

#pragma once

#include <QObject>
#include <QQmlEngine>
#include <QString>

class ObjectManager;

class IwdDpp : public QObject
{
    Q_OBJECT
    QML_ANONYMOUS
    Q_PROPERTY(bool started READ started NOTIFY changed)
    Q_PROPERTY(QString role READ role NOTIFY changed)
    Q_PROPERTY(QString uri READ uri NOTIFY changed)
public:
    IwdDpp(ObjectManager *om, const QString &path, QObject *parent = nullptr);

    QString path() const { return m_path; }
    bool started() const;
    QString role() const;   // "enrollee" | "configurator" | ""
    QString uri() const;

    Q_INVOKABLE void startEnrollee();
    Q_INVOKABLE void startConfigurator();
    Q_INVOKABLE void stop();

Q_SIGNALS:
    void changed();

private Q_SLOTS:
    void onPropertiesChanged(const QString &path, const QString &iface,
                             const QVariantMap &changedProps, const QStringList &invalidated);

private:
    ObjectManager *m_om;
    QString m_path;
};
