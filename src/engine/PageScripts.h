// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#pragma once

#include <QObject>
#include <QString>

namespace Salama {
class PageScripts : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString runScriptUrl READ runScriptUrl CONSTANT)
    Q_PROPERTY(QString runMessage READ runMessage CONSTANT)
    Q_PROPERTY(QString resultMessage READ resultMessage CONSTANT)
    Q_PROPERTY(QString newTabScriptUrl READ newTabScriptUrl CONSTANT)
    Q_PROPERTY(QString newTabMessage READ newTabMessage CONSTANT)
    Q_PROPERTY(QString songScriptUrl READ songScriptUrl CONSTANT)
    Q_PROPERTY(QString songMessage READ songMessage CONSTANT)

public:
    explicit PageScripts(QObject *parent = nullptr);

    QString runScriptUrl() const;
    QString runMessage() const;
    QString resultMessage() const;

    QString newTabScriptUrl() const;
    QString newTabMessage() const;

    QString songScriptUrl() const;
    QString songMessage() const;
};

}
