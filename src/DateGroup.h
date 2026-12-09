// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#pragma once

#include <QDate>
#include <QObject>

namespace Salama {
class DateGroup : public QObject
{
    Q_OBJECT

public:
    enum Group // NOSONAR(cpp:S3642)
    {
        InProgress,
        Today,
        Yesterday,
        LastSevenDays,
        LastThirtyDays,
        Older
    };
    Q_ENUM(Group)

    static Group of(const QDate &day, const QDate &today);
    static Group of(qint64 time);
};

}
