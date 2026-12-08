// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#include "ShareReceiver.h"

#include <QDBusAbstractAdaptor>
#include <QDBusArgument>
#include <QUrl>
#include <QVariantList>

namespace Salama {

// [X-Sailjail] Org.App (ExecDBus name); X-Maemo-Service, -Object-Path, -Method.
const char *const ShareReceiver::ServiceName = "io.github.muhnschein.salama";
const char *const ShareReceiver::OpenPath = "/open";
const char *const ShareReceiver::OpenInterface = "io.github.muhnschein.salama";

namespace {

// Share sheet's fixed path for X-Share-Methods=link.
const char *const SharePath = "/share/link";

// Adaptor needed: plain-object slot has no interface name -> caller gets UnknownInterface.
class ShareAdaptor : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.sailfishos.share")

public:
    ShareAdaptor(QObject *target, ShareReceiver *receiver)
        : QDBusAbstractAdaptor(target)
        , m_receiver(receiver)
    {
    }

public slots:
    void share(const QVariantMap &arguments)
    {
        m_receiver->receive(arguments);
    }

private:
    ShareReceiver *m_receiver;
};

class OpenAdaptor : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "io.github.muhnschein.salama")

public:
    OpenAdaptor(QObject *target, ShareReceiver *receiver)
        : QDBusAbstractAdaptor(target)
        , m_receiver(receiver)
    {
    }

public slots:
    void openUrl(const QStringList &urls)
    {
        m_receiver->open(urls);
    }

private:
    ShareReceiver *m_receiver;
};

} // namespace

ShareReceiver::ShareReceiver(QObject *parent)
    : QObject(parent)
{
}

bool ShareReceiver::registerService()
{
    return registerService(QDBusConnection::sessionBus());
}

bool ShareReceiver::registerService(QDBusConnection bus)
{
    if (!bus.isConnected()) {
        return false;
    }
    auto *target = new QObject(this);
    new ShareAdaptor(target, this);
    // Objects before name: claiming name releases launching call, must find target.
    return bus.registerObject(QLatin1String(SharePath), target) &&
           bus.registerObject(QLatin1String(OpenPath), openTarget()) &&
           bus.registerService(QLatin1String(ServiceName));
}

QObject *ShareReceiver::openTarget()
{
    if (!m_openTarget) {
        m_openTarget = new QObject(this);
        new OpenAdaptor(m_openTarget, this);
    }
    return m_openTarget;
}

void ShareReceiver::setReady()
{
    m_ready = true;
    const QStringList pending = m_pending;
    m_pending.clear();
    for (const QString &url : pending) {
        emit linkShared(url);
    }
}

void ShareReceiver::open(const QStringList &urls)
{
    if (urls.isEmpty()) {
        // Before ready: window not up yet, shows itself.
        if (m_ready) {
            emit raiseRequested();
        }
        return;
    }
    for (const QString &text : urls) {
        const QString url = linkUrl(text);
        if (!url.isEmpty()) {
            deliver(url);
        }
    }
}

void ShareReceiver::receive(const QVariantMap &arguments)
{
    const QString url = sharedUrl(arguments);
    if (!url.isEmpty()) {
        deliver(url);
    }
}

void ShareReceiver::deliver(const QString &url)
{
    // Return fast even before window: share sheet times out slow callees.
    if (m_ready) {
        emit linkShared(url);
    } else {
        m_pending.append(url);
    }
}

QString ShareReceiver::sharedUrl(const QVariantMap &arguments)
{
    const QVariantList resources = unwrap(arguments.value(QStringLiteral("resources"))).toList();
    if (resources.isEmpty()) {
        return {};
    }
    QVariant first = unwrap(resources.first());
    // Tolerate extra list wrapping from some senders.
    if (first.type() == QVariant::List) {
        const QVariantList nested = first.toList();
        first = nested.isEmpty() ? QVariant() : unwrap(nested.first());
    }
    const QVariantMap resource = unwrap(first).toMap();
    QString text = unwrap(resource.value(QStringLiteral("status"))).toString().trimmed();
    if (text.isEmpty()) {
        const QVariant data = unwrap(resource.value(QStringLiteral("data")));
        text = (data.type() == QVariant::ByteArray ? QString::fromUtf8(data.toByteArray())
                                                   : data.toString())
                   .trimmed();
    }
    return linkUrl(text);
}

QString ShareReceiver::linkUrl(const QString &text)
{
    const QUrl url(text.trimmed(), QUrl::StrictMode);
    const QString scheme = url.scheme().toLower();
    if (!url.isValid() || url.host().isEmpty() ||
        (scheme != QLatin1String("http") && scheme != QLatin1String("https"))) {
        return {};
    }
    return url.toString();
}

QVariant ShareReceiver::unwrap(const QVariant &value)
{
    if (value.userType() != qMetaTypeId<QDBusArgument>()) {
        return value;
    }
    const auto argument = value.value<QDBusArgument>();
    switch (argument.currentType()) {
    case QDBusArgument::ArrayType:
        return qdbus_cast<QVariantList>(argument);
    case QDBusArgument::MapType:
        return qdbus_cast<QVariantMap>(argument);
    case QDBusArgument::VariantType: {
        QVariant inner;
        argument >> inner;
        return inner;
    }
    default:
        return argument.asVariant();
    }
}

} // namespace Salama

#include "ShareReceiver.moc"
