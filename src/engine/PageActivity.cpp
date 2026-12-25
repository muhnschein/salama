// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#include "PageActivity.h"

namespace Salama {

namespace {

const QString DecoderTopic = QStringLiteral("media-decoder-info");
const QString CallTopic = QStringLiteral("webrtc-media-info");

const int RememberedDecoders = 256;

}

PageActivity::PageActivity(QObject *parent)
    : PageActivity(DefaultSettleDelay, DefaultSoundGraceDelay, parent)
{
}

PageActivity::PageActivity(int settleDelay, int soundGraceDelay, QObject *parent)
    : QObject(parent)
    , m_settleDelay(settleDelay)
    , m_soundGraceDelay(soundGraceDelay)
{
    m_timer.setSingleShot(true);
    connect(&m_timer, &QTimer::timeout, this, [this]() {
        if (m_background && !m_audible) {
            setAsleep(true);
        }
    });
}

QStringList PageActivity::topics() const
{
    return {DecoderTopic, CallTopic};
}

bool PageActivity::background() const
{
    return m_background;
}

void PageActivity::setBackground(bool background)
{
    if (m_background == background) {
        return;
    }
    m_background = background;
    if (background) {
        if (!m_audible) {
            fallAsleepAfter(m_settleDelay);
        }
    } else {
        m_timer.stop();
        setAsleep(false);
    }
    updateWatching();
    emit backgroundChanged();
}

bool PageActivity::audible() const
{
    return m_audible;
}

bool PageActivity::asleep() const
{
    return m_asleep;
}

bool PageActivity::watching() const
{
    return m_watching;
}

int PageActivity::settleDelay() const
{
    return m_settleDelay;
}

int PageActivity::soundGraceDelay() const
{
    return m_soundGraceDelay;
}

void PageActivity::observe(const QString &topic, const QVariant &data)
{
    const QVariantMap info = data.toMap();
    if (topic == DecoderTopic) {
        observeDecoder(info);
    } else if (topic == CallTopic) {
        m_inVideoCall = info.value(QStringLiteral("video")).toBool();
        m_inCall = info.value(QStringLiteral("audio")).toBool() || m_inVideoCall;
    } else {
        return;
    }
    updateAudible();
    updateWatching();
}

void PageActivity::observeDecoder(const QVariantMap &info)
{
    const QString owner = info.value(QStringLiteral("owner")).toString();
    const QString state = info.value(QStringLiteral("state")).toString();
    if (owner.isEmpty()) {
        return;
    }
    if (state == QLatin1String("meta")) {
        if (m_hasSound.size() >= RememberedDecoders) {
            forgetIdleDecoders();
        }
        const bool sound = info.value(QStringLiteral("a")).toBool();
        m_hasSound.insert(owner, sound);
        if (sound && info.value(QStringLiteral("v")).toBool()) {
            m_films.insert(owner);
        } else {
            m_films.remove(owner);
        }
    } else if (state == QLatin1String("play")) {
        m_playing.insert(owner);
        emit playStateChanged();
    } else {
        m_playing.remove(owner);
        emit playStateChanged();
    }
}

void PageActivity::forgetIdleDecoders()
{
    for (auto it = m_hasSound.begin(); it != m_hasSound.end();) {
        if (m_playing.contains(it.key())) {
            ++it;
        } else {
            m_films.remove(it.key());
            it = m_hasSound.erase(it);
        }
    }
}

void PageActivity::updateAudible()
{
    bool audible = m_inCall;
    for (auto it = m_playing.constBegin(); it != m_playing.constEnd(); ++it) {
        audible = audible || m_hasSound.value(*it, true);
    }
    if (m_audible == audible) {
        return;
    }
    m_audible = audible;
    if (audible) {
        m_timer.stop();
    } else if (m_background && !m_asleep) {
        fallAsleepAfter(m_soundGraceDelay);
    }
    emit audibleChanged();
}

void PageActivity::updateWatching()
{
    const bool watching = !m_background && (m_inVideoCall || m_playing.intersects(m_films));
    if (m_watching != watching) {
        m_watching = watching;
        emit watchingChanged();
    }
}

void PageActivity::setAsleep(bool asleep)
{
    if (m_asleep != asleep) {
        m_asleep = asleep;
        emit asleepChanged();
    }
}

void PageActivity::fallAsleepAfter(int delay)
{
    m_timer.start(delay);
}

}
