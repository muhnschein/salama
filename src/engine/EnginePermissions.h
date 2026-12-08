// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#pragma once

#include <QString>
#include <QVariant>
#include <QVariantMap>
#include <QVector>

namespace Salama {
namespace EnginePermissions {

constexpr int AllowAction = 1;
constexpr int DenyAction = 2;
constexpr int PromptAction = 3;
constexpr int ExpireNever = 0;

QString requestTopic();
QString listTopic();

struct Entry
{
    QString type;
    QString origin;
    int capability = 0;
};

QVector<Entry> parse(const QVariant &data);

QVariantMap request(const QString &message, const QString &origin = QString(),
                    const QString &type = QString(), int capability = 0);

QString originOf(const QString &url);
QString hostOf(const QString &origin);

}

}
