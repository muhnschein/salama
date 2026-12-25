// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#pragma once

#include <QObject>
#include <QString>

namespace Salama {

class EngineFetch : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString scriptUrl READ scriptUrl CONSTANT)
    Q_PROPERTY(QString fetchMessage READ fetchMessage CONSTANT)
    Q_PROPERTY(QString answerMessage READ answerMessage CONSTANT)

public:
    static constexpr int PictureLimit = 16 * 1024 * 1024;
    static constexpr int TextLimit = 64 * 1024;

    explicit EngineFetch(QObject *parent = nullptr);

    static QString functions();
    static QString asUrl(const QString &script);

    QString scriptUrl() const;
    QString fetchMessage() const;
    QString answerMessage() const;
};

}
