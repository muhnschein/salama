// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#pragma once

#include <QHash>
#include <QObject>
#include <QString>
#include <QVariant>
#include <QVariantMap>
#include <QVector>

namespace Salama {

class NotificationPermissions;

class WebNotifications : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString messageName READ messageName CONSTANT)
    Q_PROPERTY(QString relayScriptUrl READ relayScriptUrl CONSTANT)
    Q_PROPERTY(QString pageScript READ pageScript CONSTANT)

public:
    enum Decision // NOSONAR(cpp:S3642)
    {
        Allow = 0,
        Block = 1,
        NotNow = 2
    };
    Q_ENUM(Decision)

    static constexpr int TextLimit = 1000;
    static constexpr int MessageLimit = 1024 * 1024;
    static constexpr int IconSize = 256;

    WebNotifications(NotificationPermissions *permissions, QString iconDirectory,
                     QObject *parent = nullptr);

    QString messageName() const;
    QString relayScriptUrl() const;
    QString pageScript() const;
    QString relayScript() const;

    Q_INVOKABLE void receive(int tabId, const QVariant &data);

    Q_INVOKABLE void answer(int tabId, int decision);

    Q_INVOKABLE void activate(int key);
    Q_INVOKABLE void closed(int key);

    Q_INVOKABLE void forgetTab(int tabId);
    Q_INVOKABLE void closeAll();

    Q_INVOKABLE void popupOpening(const QString &pageUrl, const QString &topic,
                                  const QVariant &data);

    static QString replyScript(const QVariantMap &message);

    QList<int> keys() const;
    int tabOf(int key) const;

signals:
    void permissionRequested(int tabId, const QString &host);
    void permissionWithdrawn(int tabId);
    void publishRequested(int key, const QVariantMap &fields);
    void closeRequested(int key);
    void pageRequested(int tabId, const QString &script);
    void tabRequested(int tabId);

private:
    struct Shown
    {
        int key = 0;
        int tabId = 0;
        QString page;
        int id = 0;
        QString origin;
        QString tag;
        QString icon;
    };

    struct Request
    {
        int tabId = 0;
        QString page;
        int id = 0;
        QString origin;
    };

    void request(int tabId, const QString &page, int id, const QString &origin);
    void show(int tabId, const QString &page, const QVariantMap &message, const QString &origin,
              bool allowed);
    void close(int tabId, const QString &page, int id);
    void unload(int tabId);
    void reply(int tabId, const QString &page, const QVariantMap &message);
    Shown take(int key);
    QString saveIcon(int key, const QString &dataUrl);
    void removeIcon(const QString &path) const;

    NotificationPermissions *m_permissions;
    QString m_iconDirectory;
    QHash<int, Shown> m_shown;
    QVector<Request> m_requests;
    int m_nextKey = 1;
    int m_nextIcon = 1;
};

}
