// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#pragma once

class QLocale;
class QString;
class QTranslator;

namespace Salama {
bool loadTranslations(QTranslator &translator, const QLocale &locale, const QString &directory);

}
