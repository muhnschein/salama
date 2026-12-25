// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#pragma once

#include <QByteArray>
#include <QString>

namespace Salama {

struct OpenSearchEngine
{
    QString name;
    QString urlTemplate;

    bool isValid() const;
};

class OpenSearch
{
public:
    static QString marker();

    static OpenSearchEngine parse(const QByteArray &xml);

    static bool isTemplate(const QString &urlTemplate);

    static QString fill(const QString &urlTemplate, const QString &words);
};

}
