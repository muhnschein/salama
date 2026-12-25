// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#pragma once

#include <QObject>
#include <QString>

namespace Salama {
class PageClipboard : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString readTopic READ readTopic CONSTANT)
    Q_PROPERTY(QString textTopic READ textTopic CONSTANT)
    Q_PROPERTY(QString askMessage READ askMessage CONSTANT)
    Q_PROPERTY(QString answerMessage READ answerMessage CONSTANT)

public:
    explicit PageClipboard(QObject *parent = nullptr);

    QString readTopic() const;
    QString textTopic() const;
    QString askMessage() const;
    QString answerMessage() const;

    Q_INVOKABLE static QString hostOf(const QString &origin);
};

}
