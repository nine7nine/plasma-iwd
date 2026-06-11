/*
 *  plasma-iwd — net.connman.iwd.Agent implementation.
 *  Copyright 2026 and contributors — GPL-3.0-or-later
 */

#include "agent.h"
#include "iwdconstants.h"
#include "iwdmanager.h"
#include "objectmanager.h"

#include <QDBusConnection>
#include <QDebug>

Agent::Agent(IwdManager *manager)
    : QObject(manager)
    , m_manager(manager)
{
}

bool Agent::registerOnBus()
{
    if (m_registered) {
        return true;
    }
    // ExportAllSlots publishes our public slots under the interface named in the
    // Q_CLASSINFO above (net.connman.iwd.Agent).
    m_registered = QDBusConnection::systemBus().registerObject(
        QString::fromLatin1(Iwd::AgentPath), this, QDBusConnection::ExportAllSlots);
    if (!m_registered) {
        qWarning() << "plasma-iwd: failed to register auth agent object";
    }
    return m_registered;
}

quint64 Agent::begin(const QDBusObjectPath &network, RequestKind kind, const QString &knownUser)
{
    const quint64 id = m_nextId++;

    Pending p;
    p.message = message();
    p.connection = connection();
    p.kind = kind;
    m_pending.insert(id, p);

    // Defer the D-Bus reply until the user answers.
    setDelayedReply(true);

    // Resolve a friendly SSID from the cache (never dereferences — may be empty).
    const QString ssid = m_manager->objectManager()
                             ->property(network.path(), QString::fromLatin1(Iwd::IfaceNetwork),
                                        QStringLiteral("Name"))
                             .toString();

    m_manager->onSecretRequested(id, ssid, network.path(), int(kind), knownUser);
    return id;
}

void Agent::RequestPassphrase(const QDBusObjectPath &network)
{
    begin(network, Passphrase, QString());
}

void Agent::RequestPrivateKeyPassphrase(const QDBusObjectPath &network)
{
    begin(network, PrivateKey, QString());
}

void Agent::RequestUserNameAndPassword(const QDBusObjectPath &network)
{
    begin(network, UserAndPassword, QString());
}

void Agent::RequestUserPassword(const QDBusObjectPath &network, const QString &user)
{
    begin(network, Password, user);
}

void Agent::Cancel(const QString &reason)
{
    // iwd aborted the in-flight request(s). Dismiss any dialog still open; the
    // method replies themselves are completed by iwd's own error, so we only
    // need to drop our bookkeeping and tell the UI to close.
    Q_UNUSED(reason)
    const auto ids = m_pending.keys();
    for (quint64 id : ids) {
        m_pending.remove(id);
        m_manager->onSecretCanceled(id);
    }
}

void Agent::Release()
{
    // The agent has been unregistered by iwd. Drop everything.
    const auto ids = m_pending.keys();
    for (quint64 id : ids) {
        m_pending.remove(id);
        m_manager->onSecretCanceled(id);
    }
}

void Agent::respond(quint64 id, const QString &secret, const QString &password)
{
    sendReply(id, secret, password, /*cancel=*/false);
}

void Agent::dismiss(quint64 id)
{
    sendReply(id, QString(), QString(), /*cancel=*/true);
}

void Agent::sendReply(quint64 id, const QString &secret, const QString &password, bool cancel)
{
    auto it = m_pending.find(id);
    if (it == m_pending.end()) {
        // Already answered — exactly the double-reply situation that crashed
        // iwgtk. Here it is simply ignored.
        return;
    }

    const Pending p = it.value();
    m_pending.erase(it); // remove first: the reply happens exactly once

    QDBusMessage reply;
    if (cancel) {
        reply = p.message.createErrorReply(QString::fromLatin1(Iwd::ErrorCanceled),
                                           QStringLiteral("Canceled by user"));
    } else if (p.kind == UserAndPassword) {
        reply = p.message.createReply(QVariantList{secret, password});
    } else {
        reply = p.message.createReply(QVariant(secret));
    }
    p.connection.send(reply);
}
