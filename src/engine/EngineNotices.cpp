// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#include "EngineNotices.h"

namespace Salama {

EngineNotices::EngineNotices(QObject *parent)
    : QObject(parent)
{
}

QString EngineNotices::clearPrivateDataTopic() const
{
    return QStringLiteral("clear-private-data");
}

QString EngineNotices::cookiesAndSiteDataPayload() const
{
    return QStringLiteral("cookies-and-site-data");
}

QString EngineNotices::cachePayload() const
{
    return QStringLiteral("cache");
}

QString EngineNotices::passwordsPayload() const
{
    return QStringLiteral("passwords");
}

QString EngineNotices::memoryPressureTopic() const
{
    return QStringLiteral("memory-pressure");
}

QString EngineNotices::heapMinimizePayload() const
{
    return QStringLiteral("heap-minimize");
}

}
