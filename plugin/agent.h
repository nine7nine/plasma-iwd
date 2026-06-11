/*
 *  plasma-iwd — net.connman.iwd.Agent implementation.
 *  Copyright 2026 and contributors — GPL-3.0-or-later
 *
 *  iwd calls into this object when it needs a credential to complete a
 *  connection. iwgtk stored a single pending GDBusMethodInvocation and could
 *  reply to it twice (once on submit, once on window-destroy) — a crash. Here
 *  every request carries a unique id and is tracked in a map; the reply is sent
 *  exactly once and the entry is removed atomically, so a late submit or a
 *  duplicate cancel is a harmless no-op.
 */

#pragma once

#include <QDBusConnection>
#include <QDBusContext>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QHash>
#include <QObject>
#include <QString>

class IwdManager;

class Agent : public QObject, protected QDBusContext
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "net.connman.iwd.Agent")
public:
    enum RequestKind {
        Passphrase,        // RequestPassphrase
        PrivateKey,        // RequestPrivateKeyPassphrase
        UserAndPassword,   // RequestUserNameAndPassword (returns username + password)
        Password,          // RequestUserPassword (username known, returns password)
    };
    Q_ENUM(RequestKind)

    explicit Agent(IwdManager *manager);

    bool registerOnBus();

    // Called by the manager once the user has answered the prompt.
    // For UserAndPassword, `secret` is the username and `password` the password;
    // otherwise `secret` is the passphrase/password and `password` is ignored.
    void respond(quint64 id, const QString &secret, const QString &password);
    void dismiss(quint64 id);

public Q_SLOTS: // exported on D-Bus as net.connman.iwd.Agent
    void Release();
    void Cancel(const QString &reason);
    void RequestPassphrase(const QDBusObjectPath &network);
    void RequestPrivateKeyPassphrase(const QDBusObjectPath &network);
    void RequestUserNameAndPassword(const QDBusObjectPath &network);
    void RequestUserPassword(const QDBusObjectPath &network, const QString &user);

private:
    struct Pending {
        QDBusMessage message;     // the call to reply to (delayed)
        QDBusConnection connection = QDBusConnection(QString());
        RequestKind kind;
    };

    quint64 begin(const QDBusObjectPath &network, RequestKind kind, const QString &knownUser);
    void sendReply(quint64 id, const QString &secret, const QString &password, bool cancel);

    IwdManager *m_manager;
    QHash<quint64, Pending> m_pending;
    quint64 m_nextId = 1;
    bool m_registered = false;
};
