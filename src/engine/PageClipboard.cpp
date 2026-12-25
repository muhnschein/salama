// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#include "engine/PageClipboard.h"

#include "engine/EnginePermissions.h"

namespace Salama {

PageClipboard::PageClipboard(QObject *parent)
    : QObject(parent)
{
}

QString PageClipboard::readTopic() const
{
    return QStringLiteral("clipboard:getdata");
}

QString PageClipboard::textTopic() const
{
    return QStringLiteral("embedui:clipboard");
}

QString PageClipboard::askMessage() const
{
    return QStringLiteral("embed:clipboardreadpaste");
}

QString PageClipboard::answerMessage() const
{
    return QStringLiteral("embedui:clipboardreadpasteresponse");
}

QString PageClipboard::hostOf(const QString &origin)
{
    return EnginePermissions::hostOf(origin);
}

}
