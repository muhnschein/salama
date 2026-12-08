// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#pragma once

#include <QString>
#include <QStringList>

namespace Salama {
class SearchWords
{
public:
    explicit SearchWords(const QString &text = QString());

    const QStringList &words() const;
    bool isEmpty() const;

    bool matches(const QStringList &fields) const;

    bool prefixes(const QString &text) const;
    bool prefixesAWordOf(const QString &text) const;

    QString marked(const QString &text) const;

private:
    QStringList m_words;
};

}
