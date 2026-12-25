// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#pragma once

#include <QHash>
#include <QObject>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QVariant>

namespace Salama {
class PageActivity : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QStringList topics READ topics CONSTANT)
    Q_PROPERTY(bool background READ background WRITE setBackground NOTIFY backgroundChanged)
    Q_PROPERTY(bool audible READ audible NOTIFY audibleChanged)
    Q_PROPERTY(bool asleep READ asleep NOTIFY asleepChanged)
    Q_PROPERTY(bool watching READ watching NOTIFY watchingChanged)
    Q_PROPERTY(int settleDelay READ settleDelay CONSTANT)
    Q_PROPERTY(int soundGraceDelay READ soundGraceDelay CONSTANT)

public:
    static constexpr int DefaultSettleDelay = 1000;
    static constexpr int DefaultSoundGraceDelay = 5000;

    explicit PageActivity(QObject *parent = nullptr);
    PageActivity(int settleDelay, int soundGraceDelay, QObject *parent = nullptr);

    QStringList topics() const;

    bool background() const;
    void setBackground(bool background);

    bool audible() const;
    bool asleep() const;
    bool watching() const;
    int settleDelay() const;
    int soundGraceDelay() const;

    Q_INVOKABLE void observe(const QString &topic, const QVariant &data);

signals:
    void backgroundChanged();
    void audibleChanged();
    void asleepChanged();
    void watchingChanged();
    void playStateChanged();

private:
    void observeDecoder(const QVariantMap &info);
    void forgetIdleDecoders();
    void updateAudible();
    void updateWatching();
    void setAsleep(bool asleep);
    void fallAsleepAfter(int delay);

    int m_settleDelay;
    int m_soundGraceDelay;
    QTimer m_timer;
    bool m_background = false;
    bool m_audible = false;
    bool m_asleep = false;
    bool m_inCall = false;
    bool m_inVideoCall = false;
    bool m_watching = false;
    QHash<QString, bool> m_hasSound;
    QSet<QString> m_playing;
    QSet<QString> m_films;
};

}
