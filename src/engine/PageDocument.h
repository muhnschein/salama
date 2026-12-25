// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#pragma once

#include <QObject>
#include <QString>
#include <QVariant>

namespace Salama {

class PageDocument : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString scriptUrl READ scriptUrl CONSTANT)
    Q_PROPERTY(QString message READ message CONSTANT)

public:
    using QObject::QObject;

    QString scriptUrl() const;
    QString script() const;
    QString message() const;

    Q_INVOKABLE static bool isError(const QVariant &data);
};

}
