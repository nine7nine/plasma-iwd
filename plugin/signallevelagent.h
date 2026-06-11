/*
 *  plasma-iwd — net.connman.iwd.SignalLevelAgent implementation.
 *  Copyright 2026 and contributors — GPL-3.0-or-later
 *
 *  iwd pushes signal-strength buckets to a registered SignalLevelAgent instead
 *  of us polling. One agent object serves every station; the device path in the
 *  Changed() callback says which station the update belongs to.
 */

#pragma once

#include <QDBusObjectPath>
#include <QObject>

class SignalLevelAgent : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "net.connman.iwd.SignalLevelAgent")
public:
    explicit SignalLevelAgent(QObject *parent = nullptr);

    bool registerOnBus();
    QString path() const;

public Q_SLOTS: // exported on D-Bus
    void Changed(const QDBusObjectPath &device, uchar level);
    void Release(const QDBusObjectPath &device);

Q_SIGNALS:
    // level is the threshold bucket: 0 == strongest, 4 == none.
    void levelChanged(const QString &devicePath, int level);
    void released(const QString &devicePath);

private:
    bool m_registered = false;
};
