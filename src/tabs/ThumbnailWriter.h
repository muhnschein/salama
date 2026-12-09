// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#pragma once

#include <QImage>
#include <QObject>
#include <QString>
#include <QThreadPool>

namespace Salama {
class ThumbnailWriter : public QObject
{
    Q_OBJECT

public:
    explicit ThumbnailWriter(QObject *parent = nullptr);
    ~ThumbnailWriter() override;

    void write(int tabId, const QImage &image, const QString &path);
    void waitForDone();

signals:
    void written(int tabId, const QString &requested, const QString &path, bool saved);

private:
    QThreadPool m_pool;
};

}
