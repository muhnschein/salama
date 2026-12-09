// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#include "Translations.h"

#include <QLocale>
#include <QString>
#include <QTranslator>

namespace Salama {

bool loadTranslations(QTranslator &translator, const QLocale &locale, const QString &directory)
{
    return translator.load(locale, QStringLiteral("harbour-salama"), QStringLiteral("-"), directory,
                           QStringLiteral(".qm"));
}

}
