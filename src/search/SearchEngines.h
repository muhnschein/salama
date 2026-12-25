// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#pragma once

#include "settings/SettingsSection.h"

#include <QSet>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVector>

namespace Salama {

QString defaultSearchEngine();
QString withoutWww(const QString &host);

class SearchEngines : public SettingsSection
{
    Q_OBJECT
    Q_PROPERTY(QStringList engineNames READ engineNames NOTIFY enginesChanged)
    Q_PROPERTY(QStringList engineKeys READ engineKeys NOTIFY enginesChanged)
    Q_PROPERTY(QStringList engineHosts READ engineHosts NOTIFY enginesChanged)
    Q_PROPERTY(int addedCount READ addedCount NOTIFY enginesChanged)
    Q_PROPERTY(QVariantList foundEngines READ foundEngines NOTIFY foundChanged)

public:
    explicit SearchEngines(QSettings &file, QObject *parent = nullptr);

    QStringList engineNames() const;
    QStringList engineKeys() const;
    QStringList engineHosts() const;
    int addedCount() const;
    QVariantList foundEngines() const;

    struct Results
    {
        QString host;
        QString path;
        QString parameter;
        QString pathSuffix;
    };

    int indexOf(const QString &key) const;
    int count() const;
    QString keyAt(int index) const;
    QString templateAt(int index) const;

    Q_INVOKABLE bool askForEngine(const QString &title, const QString &href);
    Q_INVOKABLE bool offerEngine(const QString &title, const QString &href, const QString &host,
                                 const QString &description);
    Q_INVOKABLE bool addFoundEngine(const QString &href);
    Q_INVOKABLE void forgetFoundEngine(const QString &href);
    Q_INVOKABLE void forgetFoundEngines();
    Q_INVOKABLE void removeAddedEngine(const QString &key);
    Q_INVOKABLE void removeAddedEngines();

    bool isSearchUrl(const QString &url) const;

signals:
    void enginesChanged();
    void foundChanged();
    void engineAdded(const QString &key);

private:
    struct Engine
    {
        QString key;
        QString name;
        QString urlTemplate;
        QString host;
        QString href;
    };

    struct Found
    {
        QString title;
        QString href;
        QString host;
        QString name;
        QString urlTemplate;
    };

    void rebuildResults();
    QVector<Engine> engines() const;
    bool mayOffer(const QString &title, const QString &href) const;
    bool hasEngineNamed(const QString &name) const;
    QString uniqueKey(const QString &name) const;
    void readStored();
    void store();
    void enginesWereChanged();

    QVector<Engine> m_added;
    QVector<Found> m_found;
    QVector<Results> m_results;
    QSet<QString> m_asked;
};

}
