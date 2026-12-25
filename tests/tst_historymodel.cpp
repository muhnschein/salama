// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#include "DateGroup.h"
#include "history/HistoryModel.h"
#include "storage/Storage.h"

#include <QDateTime>
#include <QSignalSpy>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>
#include <cmath>

using Salama::DateGroup;
using Salama::HistoryModel;
using Salama::Storage;

class tst_historymodel : public QObject
{
    Q_OBJECT

private slots:
    void visitsAndCounts();
    void ignoresUnrecordableUrls();
    void search();
    void searchFindsWordsInAnyCase_data();
    void searchFindsWordsInAnyCase();
    void searchTakesSignsAsTyped();
    void blankSearchShowsAll();
    void titles();
    void removeAndClear();
    void prunesAndLimits();
    void wholeTable();
    void clearSince();
    void rangeStart();
    void learnsWhatWasTyped();
    void learningWearsDown();
    void learningGoesWithThePage();
    void favicons();
    void removeByUrl();
    void dateGroups_data();
    void dateGroups();
    void dateGroupRole();
    void markedRoles();
    void visitMovesRow();
    void visitPastFetchedRows();
    void fetchesOlderPages();
    void fetchesOlderMatches();
    void prunesLastFetchedRow();
    void visitWhileSearching();
    void visitBelowFutureRows();
    void prunesDuringSession();
    void prunesTiedRows();
    void tellsEveryWrite();
};

namespace {

QVariant role(const HistoryModel &model, int row, int role)
{
    return model.data(model.index(row, 0), role);
}

void addHistory(const Storage &storage, const QString &url, qint64 date)
{
    QSqlQuery insert(storage.database());
    insert.prepare(QStringLiteral("INSERT INTO browser_history (url, date) VALUES (?, ?)"));
    insert.addBindValue(url);
    insert.addBindValue(date);
    QVERIFY(insert.exec());
}

int inputsInDatabase(const Storage &storage)
{
    QSqlQuery query(storage.database());
    query.exec(QStringLiteral("SELECT COUNT(*) FROM input_history"));
    return query.next() ? query.value(0).toInt() : -1;
}

int rowsInDatabase(const Storage &storage)
{
    QSqlQuery query(storage.database());
    query.exec(QStringLiteral("SELECT COUNT(*) FROM browser_history"));
    return query.next() ? query.value(0).toInt() : -1;
}

void addPages(const Storage &storage, int count, qint64 base)
{
    QSqlQuery query(storage.database());
    QVERIFY(query.exec(QStringLiteral("BEGIN")));
    QSqlQuery insert(storage.database());
    insert.prepare(QStringLiteral("INSERT INTO browser_history (url, title, visited_count, date, "
                                  "favicon) VALUES (?, ?, ?, ?, ?)"));
    for (int i = 0; i < count; ++i) {
        insert.addBindValue(QStringLiteral("https://page%1.example/").arg(i));
        insert.addBindValue(QStringLiteral("Page %1").arg(i));
        insert.addBindValue(i % 5 + 1);
        insert.addBindValue(base + i);
        insert.addBindValue(i % 3 == 0 ? QStringLiteral("icon%1.png").arg(i) : QStringLiteral(""));
        QVERIFY(insert.exec());
    }
    QVERIFY(query.exec(QStringLiteral("COMMIT")));
}

QStringList shown(const HistoryModel &model)
{
    QStringList rows;
    for (int row = 0; row < model.rowCount(); ++row) {
        rows.append(QStringLiteral("%1|%2|%3|%4|%5")
                        .arg(role(model, row, roleId(HistoryModel::Role::Url)).toString(),
                             role(model, row, roleId(HistoryModel::Role::Title)).toString(),
                             role(model, row, roleId(HistoryModel::Role::VisitCount)).toString(),
                             QString::number(role(model, row, roleId(HistoryModel::Role::Date))
                                                 .toDateTime()
                                                 .toMSecsSinceEpoch()),
                             role(model, row, roleId(HistoryModel::Role::Favicon)).toString()));
    }
    return rows;
}

QStringList whole(const Storage &storage)
{
    HistoryModel fresh(storage);
    while (fresh.canFetchMore(QModelIndex())) {
        fresh.fetchMore(QModelIndex());
    }
    return shown(fresh);
}

QStringList reloaded(const Storage &storage, const QString &term = QString())
{
    HistoryModel fresh(storage);
    fresh.setSearchTerm(term);
    return shown(fresh);
}

}

void tst_historymodel::visitsAndCounts()
{
    QTemporaryDir dir;
    Storage storage(dir.path());
    HistoryModel model(storage);
    QSignalSpy countSpy(&model, &HistoryModel::countChanged);
    QCOMPARE(model.count(), 0);
    QCOMPARE(model.rowCount(model.index(0, 0)), 0);

    model.visit(QStringLiteral("https://a.example/"), QStringLiteral("A"));
    model.visit(QStringLiteral("https://b.example/"));
    QCOMPARE(model.count(), 2);
    QCOMPARE(model.rowCount(), 2);
    QCOMPARE(countSpy.count(), 2);
    QCOMPARE(role(model, 0, roleId(HistoryModel::Role::Url)).toString(),
             QStringLiteral("https://b.example/"));
    QCOMPARE(role(model, 0, roleId(HistoryModel::Role::Title)).toString(),
             QStringLiteral("https://b.example/"));
    QCOMPARE(role(model, 1, roleId(HistoryModel::Role::Title)).toString(), QStringLiteral("A"));
    QCOMPARE(role(model, 1, roleId(HistoryModel::Role::VisitCount)).toInt(), 1);
    QVERIFY(role(model, 1, roleId(HistoryModel::Role::Date)).toDateTime().isValid());
    QVERIFY(!role(model, 1, Qt::DisplayRole).isValid());
    QVERIFY(!role(model, 5, roleId(HistoryModel::Role::Url)).isValid());
    QCOMPARE(model.roleNames().value(roleId(HistoryModel::Role::VisitCount)),
             QByteArrayLiteral("visitCount"));

    model.visit(QStringLiteral("https://a.example/"));
    QCOMPARE(model.count(), 2);
    QCOMPARE(role(model, 0, roleId(HistoryModel::Role::Url)).toString(),
             QStringLiteral("https://a.example/"));
    QCOMPARE(role(model, 0, roleId(HistoryModel::Role::VisitCount)).toInt(), 2);
    QCOMPARE(role(model, 0, roleId(HistoryModel::Role::Title)).toString(), QStringLiteral("A"));

    model.visit(QStringLiteral("https://a.example/"), QStringLiteral("A again"));
    QCOMPARE(role(model, 0, roleId(HistoryModel::Role::Title)).toString(),
             QStringLiteral("A again"));
    QCOMPARE(role(model, 0, roleId(HistoryModel::Role::VisitCount)).toInt(), 3);
}

void tst_historymodel::ignoresUnrecordableUrls()
{
    QTemporaryDir dir;
    Storage storage(dir.path());
    HistoryModel model(storage);
    model.visit(QString());
    model.visit(QStringLiteral("about:blank"));
    model.updateTitle(QStringLiteral("about:blank"), QStringLiteral("Blank"));
    QCOMPARE(model.count(), 0);
}

void tst_historymodel::search()
{
    QTemporaryDir dir;
    Storage storage(dir.path());
    HistoryModel model(storage);
    model.visit(QStringLiteral("https://sailfishos.org/"), QStringLiteral("Sailfish OS"));
    model.visit(QStringLiteral("https://example.org/"), QStringLiteral("Example"));
    model.visit(QStringLiteral("https://duckduckgo.com/?q=sailfish"), QStringLiteral("Search"));

    QSignalSpy termSpy(&model, &HistoryModel::searchTermChanged);
    model.setSearchTerm(QStringLiteral("sailfish"));
    QCOMPARE(termSpy.count(), 1);
    QCOMPARE(model.searchTerm(), QStringLiteral("sailfish"));
    QCOMPARE(model.count(), 2);
    model.setSearchTerm(QStringLiteral("sailfish"));
    QCOMPARE(termSpy.count(), 1);

    model.setSearchTerm(QStringLiteral("EXAMPLE"));
    QCOMPARE(model.count(), 1);
    QCOMPARE(role(model, 0, roleId(HistoryModel::Role::Title)).toString(),
             QStringLiteral("Example"));

    model.visit(QStringLiteral("https://another.example/"));
    QCOMPARE(model.count(), 2);

    model.setSearchTerm(QString());
    QCOMPARE(model.count(), 4);
}

void tst_historymodel::searchFindsWordsInAnyCase_data()
{
    QTest::addColumn<QString>("typed");
    QTest::newRow("umlaut") << QStringLiteral("österreich");
    QTest::newRow("cyrillic") << QStringLiteral("москва");
    QTest::newRow("space after word") << QStringLiteral("wetter ");
    QTest::newRow("two words") << QStringLiteral("wetter österreich");
    QTest::newRow("words of title and address") << QStringLiteral("wetter example");
}

void tst_historymodel::searchFindsWordsInAnyCase()
{
    QFETCH(QString, typed);
    QTemporaryDir dir;
    Storage storage(dir.path());
    HistoryModel model(storage);
    model.visit(QStringLiteral("https://karte.example/"),
                QStringLiteral("Österreich, Москва: Wetter"));
    model.visit(QStringLiteral("https://news.example/"), QStringLiteral("News"));
    model.setSearchTerm(typed);
    QCOMPARE(model.count(), 1);
    QCOMPARE(role(model, 0, roleId(HistoryModel::Role::Url)).toString(),
             QStringLiteral("https://karte.example/"));
}

void tst_historymodel::searchTakesSignsAsTyped()
{
    QTemporaryDir dir;
    Storage storage(dir.path());
    HistoryModel model(storage);
    model.visit(QStringLiteral("https://sale.example/"), QStringLiteral("50% off"));
    model.visit(QStringLiteral("https://news.example/"), QStringLiteral("News"));
    model.setSearchTerm(QStringLiteral("%"));
    QCOMPARE(model.count(), 1);
    model.setSearchTerm(QStringLiteral("n_ws"));
    QCOMPARE(model.count(), 0);
}

void tst_historymodel::blankSearchShowsAll()
{
    QTemporaryDir dir;
    Storage storage(dir.path());
    HistoryModel model(storage);
    model.visit(QStringLiteral("https://a.example/"));
    model.visit(QStringLiteral("https://b.example/"));
    model.setSearchTerm(QStringLiteral("  "));
    QCOMPARE(model.count(), 2);
    QSignalSpy resetSpy(&model, &HistoryModel::modelReset);
    model.visit(QStringLiteral("https://c.example/"));
    QCOMPARE(resetSpy.count(), 0);
    QCOMPARE(model.count(), 3);
}

void tst_historymodel::titles()
{
    QTemporaryDir dir;
    Storage storage(dir.path());
    HistoryModel model(storage);
    model.visit(QStringLiteral("https://a.example/"));
    model.visit(QStringLiteral("https://b.example/"));
    QSignalSpy rowSpy(&model, &HistoryModel::dataChanged);

    model.updateTitle(QStringLiteral("https://a.example/"), QStringLiteral("Alpha"));
    QCOMPARE(rowSpy.count(), 1);
    QCOMPARE(role(model, 1, roleId(HistoryModel::Role::Title)).toString(), QStringLiteral("Alpha"));
    model.updateTitle(QStringLiteral("https://a.example/"), QStringLiteral("Alpha"));
    model.updateTitle(QStringLiteral("https://a.example/"), QString());
    model.updateTitle(QStringLiteral("https://missing.example/"), QStringLiteral("Nope"));
    QCOMPARE(rowSpy.count(), 1);

    HistoryModel reloaded(storage);
    QCOMPARE(role(reloaded, 1, roleId(HistoryModel::Role::Title)).toString(),
             QStringLiteral("Alpha"));
}

void tst_historymodel::removeAndClear()
{
    QTemporaryDir dir;
    Storage storage(dir.path());
    HistoryModel model(storage);
    model.visit(QStringLiteral("https://a.example/"));
    model.visit(QStringLiteral("https://b.example/"));
    model.visit(QStringLiteral("https://c.example/"));
    QCOMPARE(model.pageCount(), 3);
    QSignalSpy countSpy(&model, &HistoryModel::countChanged);
    QSignalSpy pagesSpy(&model, &HistoryModel::pageCountChanged);

    model.remove(1);
    QCOMPARE(model.count(), 2);
    QCOMPARE(countSpy.count(), 1);
    QCOMPARE(model.pageCount(), 2);
    QCOMPARE(pagesSpy.count(), 1);
    QCOMPARE(role(model, 1, roleId(HistoryModel::Role::Url)).toString(),
             QStringLiteral("https://a.example/"));
    QCOMPARE(rowsInDatabase(storage), 2);

    model.remove(-1);
    model.remove(2);
    QCOMPARE(model.count(), 2);

    model.clear();
    QCOMPARE(model.count(), 0);
    QCOMPARE(rowsInDatabase(storage), 0);
    QCOMPARE(model.pageCount(), 0);
    QCOMPARE(pagesSpy.count(), 2);
}

void tst_historymodel::prunesAndLimits()
{
    QTemporaryDir dir;
    Storage storage(dir.path());
    {
        QSqlQuery query(storage.database());
        QVERIFY(query.exec(QStringLiteral("BEGIN")));
        for (int i = 0; i < HistoryModel::MaxEntries + 25; ++i) {
            QSqlQuery insert(storage.database());
            insert.prepare(
                QStringLiteral("INSERT INTO browser_history (url, title, date) VALUES (?, '', ?)"));
            insert.addBindValue(QStringLiteral("https://site%1.example/").arg(i));
            insert.addBindValue(i);
            QVERIFY(insert.exec());
        }
        QVERIFY(query.exec(QStringLiteral("COMMIT")));
    }
    HistoryModel model(storage);
    QCOMPARE(rowsInDatabase(storage), HistoryModel::MaxEntries);
    QCOMPARE(model.count(), HistoryModel::FetchSize);
    QCOMPARE(model.pageCount(), HistoryModel::MaxEntries);
    QCOMPARE(role(model, 0, roleId(HistoryModel::Role::Url)).toString(),
             QStringLiteral("https://site%1.example/").arg(HistoryModel::MaxEntries + 24));
}

void tst_historymodel::wholeTable()
{
    QTemporaryDir dir;
    Storage storage(dir.path());
    {
        QSqlQuery query(storage.database());
        QVERIFY(query.exec(QStringLiteral("BEGIN")));
        for (int i = 0; i < HistoryModel::FetchSize + 10; ++i) {
            QSqlQuery insert(storage.database());
            insert.prepare(QStringLiteral("INSERT INTO browser_history (url, title, date, "
                                          "visited_count) VALUES (?, ?, ?, ?)"));
            insert.addBindValue(QStringLiteral("https://site%1.example/").arg(i));
            insert.addBindValue(QStringLiteral("Site %1").arg(i));
            insert.addBindValue(1000 + i);
            insert.addBindValue(i % 3 + 1);
            QVERIFY(insert.exec());
        }
        QVERIFY(query.exec(QStringLiteral("COMMIT")));
    }
    HistoryModel model(storage);
    model.setSearchTerm(QStringLiteral("site1"));
    QVERIFY(model.count() < HistoryModel::FetchSize);
    QCOMPARE(model.pageCount(), HistoryModel::FetchSize + 10);

    const QList<HistoryModel::Entry> entries = model.allEntries();
    QCOMPARE(entries.count(), HistoryModel::FetchSize + 10);
    const HistoryModel::Entry &newest = entries.first();
    QCOMPARE(newest.url,
             QStringLiteral("https://site%1.example/").arg(HistoryModel::FetchSize + 9));
    QCOMPARE(newest.title, QStringLiteral("Site %1").arg(HistoryModel::FetchSize + 9));
    QCOMPARE(newest.date.toMSecsSinceEpoch(), qint64(1000 + HistoryModel::FetchSize + 9));
    QCOMPARE(newest.visitCount, (HistoryModel::FetchSize + 9) % 3 + 1);
    QVERIFY(newest.id > 0);
    QCOMPARE(entries.last().url, QStringLiteral("https://site0.example/"));

    model.visit(QStringLiteral("https://new.example/"), QStringLiteral("New"));
    QCOMPARE(model.allEntries().first().url, QStringLiteral("https://new.example/"));
    QCOMPARE(model.allEntries().first().visitCount, 1);
    model.clear();
    QVERIFY(model.allEntries().isEmpty());
}

void tst_historymodel::clearSince()
{
    QTemporaryDir dir;
    Storage storage(dir.path());
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    const qint64 minute = qint64(60) * 1000;
    addHistory(storage, QStringLiteral("https://old.example/"), now - 600 * minute);
    addHistory(storage, QStringLiteral("https://new.example/"), now - minute);
    HistoryModel model(storage);
    QCOMPARE(model.count(), 2);
    model.recordInput(QStringLiteral("new"), QStringLiteral("https://new.example/"));
    QCOMPARE(inputsInDatabase(storage), 1);
    QCOMPARE(model.countSince(double(now - 60 * minute)), 1);
    QCOMPARE(model.countSince(double(now - 601 * minute)), 2);
    QCOMPARE(model.countSince(0), 2);
    QCOMPARE(model.countSince(-1), 2);
    QCOMPARE(model.countSince(double(now + minute)), 0);

    model.clearSince(double(now - 60 * minute));
    QCOMPARE(model.count(), 1);
    QCOMPARE(role(model, 0, roleId(HistoryModel::Role::Url)).toString(),
             QStringLiteral("https://old.example/"));
    QCOMPARE(inputsInDatabase(storage), 0);

    model.recordInput(QStringLiteral("old"), QStringLiteral("https://old.example/"));
    model.clearSince(-1);
    QCOMPARE(model.count(), 0);
    QCOMPARE(rowsInDatabase(storage), 0);
    QCOMPARE(inputsInDatabase(storage), 0);
}

void tst_historymodel::rangeStart()
{
    const QDateTime now(QDate(2026, 9, 25), QTime(14, 30));
    const qint64 at = now.toMSecsSinceEpoch();
    const qint64 hour = qint64(60) * 60 * 1000;
    QCOMPARE(HistoryModel::rangeStart(HistoryModel::ClearLastHour, now), at - hour);
    QCOMPARE(HistoryModel::rangeStart(HistoryModel::ClearLastTwoHours, now), at - 2 * hour);
    QCOMPARE(HistoryModel::rangeStart(HistoryModel::ClearLastFourHours, now), at - 4 * hour);
    QCOMPARE(HistoryModel::rangeStart(HistoryModel::ClearToday, now),
             QDateTime(QDate(2026, 9, 25), QTime(0, 0)).toMSecsSinceEpoch());
    QCOMPARE(HistoryModel::rangeStart(HistoryModel::ClearEverything, now), qint64(0));
    QCOMPARE(HistoryModel::rangeStart(-1, now), qint64(0));
    QCOMPARE(HistoryModel::rangeStart(99, now), qint64(0));
    const double hourAgo = HistoryModel::rangeStart(HistoryModel::ClearLastHour);
    QVERIFY(qAbs(hourAgo - double(QDateTime::currentMSecsSinceEpoch() - hour)) < 60 * 1000);
    QCOMPARE(HistoryModel::rangeStart(HistoryModel::ClearEverything), 0.0);
}

void tst_historymodel::learnsWhatWasTyped()
{
    QTemporaryDir dir;
    Storage storage(dir.path());
    HistoryModel model(storage);
    const QString hub = QStringLiteral("https://github.com/");
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    QVERIFY(model.inputRanks(QStringLiteral("gh"), now).isEmpty());

    model.recordInput(QStringLiteral("  GH "), hub);
    QCOMPARE(model.inputRanks(QStringLiteral("gh"), now).value(hub), 2.0);
    QCOMPARE(model.inputRanks(QStringLiteral("G"), now).value(hub), 1.0);
    QVERIFY(model.inputRanks(QStringLiteral("ghx"), now).isEmpty());
    QVERIFY(model.inputRanks(QStringLiteral("  "), now).isEmpty());

    model.recordInput(QStringLiteral("gh"), hub);
    QCOMPARE(model.inputRanks(QStringLiteral("gh"), now).value(hub), 2 * 1.9);
    model.recordInput(QStringLiteral("g"), hub);
    QCOMPARE(model.inputRanks(QStringLiteral("g"), now).value(hub), 2.0);
    QCOMPARE(inputsInDatabase(storage), 2);

    model.recordInput(QString(), hub);
    model.recordInput(QStringLiteral("about"), QStringLiteral("about:blank"));
    QCOMPARE(inputsInDatabase(storage), 2);
}

void tst_historymodel::learningWearsDown()
{
    QTemporaryDir dir;
    Storage storage(dir.path());
    const QString url = QStringLiteral("https://a.example/");
    {
        HistoryModel model(storage);
        model.recordInput(QStringLiteral("a"), url);
        const qint64 now = QDateTime::currentMSecsSinceEpoch();
        const qint64 later = now + 10 * qint64(24) * 60 * 60 * 1000;
        QVERIFY(qAbs(model.inputRanks(QStringLiteral("a"), later).value(url) -
                     2 * std::pow(0.975, 10)) < 1e-6);
        QCOMPARE(model.inputRanks(QStringLiteral("a"), now - 1000).value(url), 2.0);

        QSqlQuery insert(storage.database());
        insert.prepare(QStringLiteral("INSERT INTO input_history (input, url, use_count, used) "
                                      "VALUES (?, ?, 1, ?)"));
        for (int i = 0; i < HistoryModel::MaxInputs + 5; ++i) {
            insert.addBindValue(QStringLiteral("old %1").arg(i));
            insert.addBindValue(url);
            insert.addBindValue(i);
            QVERIFY(insert.exec());
        }
    }
    HistoryModel reopened(storage);
    QCOMPARE(inputsInDatabase(storage), int(HistoryModel::MaxInputs));
    QVERIFY(reopened.inputRanks(QStringLiteral("a"), QDateTime::currentMSecsSinceEpoch())
                .contains(url));
    QVERIFY(reopened.inputRanks(QStringLiteral("old 0"), QDateTime::currentMSecsSinceEpoch())
                .isEmpty());
}

void tst_historymodel::learningGoesWithThePage()
{
    QTemporaryDir dir;
    Storage storage(dir.path());
    HistoryModel model(storage);
    model.visit(QStringLiteral("https://a.example/"));
    model.visit(QStringLiteral("https://b.example/"));
    model.recordInput(QStringLiteral("x"), QStringLiteral("https://a.example/"));
    model.recordInput(QStringLiteral("x"), QStringLiteral("https://b.example/"));
    QCOMPARE(role(model, 0, roleId(HistoryModel::Role::Url)).toString(),
             QStringLiteral("https://b.example/"));
    model.remove(0);
    const QHash<QString, double> ranks =
        model.inputRanks(QStringLiteral("x"), QDateTime::currentMSecsSinceEpoch());
    QCOMPARE(ranks.keys(), QList<QString>{QStringLiteral("https://a.example/")});
    model.clear();
    QCOMPARE(inputsInDatabase(storage), 0);
}

void tst_historymodel::favicons()
{
    QTemporaryDir dir;
    Storage storage(dir.path());
    const QString url = QStringLiteral("https://a.example/");
    {
        HistoryModel model(storage);
        QCOMPARE(model.roleNames().value(roleId(HistoryModel::Role::Favicon)),
                 QByteArrayLiteral("favicon"));
        model.visit(url);
        QVERIFY(role(model, 0, roleId(HistoryModel::Role::Favicon)).toString().isEmpty());
        QSignalSpy changed(&model, &HistoryModel::dataChanged);
        model.updateFavicon(url, QStringLiteral("https://a.example/icon.png"));
        QCOMPARE(changed.count(), 1);
        QCOMPARE(role(model, 0, roleId(HistoryModel::Role::Favicon)).toString(),
                 QStringLiteral("https://a.example/icon.png"));
        model.updateFavicon(QStringLiteral("https://b.example/"), QStringLiteral("b.png"));
        model.updateFavicon(QStringLiteral("about:blank"), QStringLiteral("c.png"));
        model.updateFavicon(url, QStringLiteral("https://a.example/icon.png"));
        QCOMPARE(changed.count(), 1);
        QCOMPARE(model.count(), 1);
    }
    HistoryModel reopened(storage);
    QCOMPARE(reopened.allEntries().first().favicon, QStringLiteral("https://a.example/icon.png"));
}

void tst_historymodel::removeByUrl()
{
    QTemporaryDir dir;
    Storage storage(dir.path());
    HistoryModel model(storage);
    model.visit(QStringLiteral("https://a.example/"));
    model.visit(QStringLiteral("https://b.example/"));
    model.recordInput(QStringLiteral("x"), QStringLiteral("https://a.example/"));
    model.recordInput(QStringLiteral("x"), QStringLiteral("https://b.example/"));
    model.setSearchTerm(QStringLiteral("b.example"));
    QCOMPARE(model.count(), 1);

    QSignalSpy resetSpy(&model, &HistoryModel::modelReset);
    model.removeUrl(QStringLiteral("https://a.example/"));
    QCOMPARE(resetSpy.count(), 1);
    QCOMPARE(rowsInDatabase(storage), 1);
    QCOMPARE(model.inputRanks(QStringLiteral("x"), QDateTime::currentMSecsSinceEpoch()).keys(),
             QList<QString>{QStringLiteral("https://b.example/")});
    model.removeUrl(QStringLiteral("https://nowhere.example/"));
    QCOMPARE(resetSpy.count(), 1);
    model.removeUrl(QStringLiteral("https://b.example/"));
    QCOMPARE(model.count(), 0);
    QCOMPARE(rowsInDatabase(storage), 0);
    QCOMPARE(inputsInDatabase(storage), 0);
}

void tst_historymodel::dateGroups_data()
{
    QTest::addColumn<QDate>("day");
    QTest::addColumn<QDate>("today");
    QTest::addColumn<int>("group");
    const QDate today(2026, 10, 19);
    QTest::newRow("today") << today << today << int(DateGroup::Today);
    QTest::newRow("clock moved back") << today.addDays(2) << today << int(DateGroup::Today);
    QTest::newRow("yesterday") << today.addDays(-1) << today << int(DateGroup::Yesterday);
    QTest::newRow("2 days") << today.addDays(-2) << today << int(DateGroup::LastSevenDays);
    QTest::newRow("6 days") << today.addDays(-6) << today << int(DateGroup::LastSevenDays);
    QTest::newRow("7 days") << today.addDays(-7) << today << int(DateGroup::LastThirtyDays);
    QTest::newRow("29 days") << today.addDays(-29) << today << int(DateGroup::LastThirtyDays);
    QTest::newRow("30 days") << today.addDays(-30) << today << int(DateGroup::Older);
    QTest::newRow("years") << QDate(2001, 1, 1) << today << int(DateGroup::Older);
    QTest::newRow("new year's eve")
        << QDate(2026, 12, 31) << QDate(2027, 1, 1) << int(DateGroup::Yesterday);
}

void tst_historymodel::dateGroups()
{
    QFETCH(QDate, day);
    QFETCH(QDate, today);
    QFETCH(int, group);
    QCOMPARE(int(DateGroup::of(day, today)), group);
}

void tst_historymodel::dateGroupRole()
{
    QTemporaryDir dir;
    Storage storage(dir.path());
    const auto noon = [](int daysAgo) {
        return QDateTime(QDate::currentDate().addDays(-daysAgo), QTime(12, 0)).toMSecsSinceEpoch();
    };
    addHistory(storage, QStringLiteral("https://older.example/"), noon(40));
    addHistory(storage, QStringLiteral("https://month.example/"), noon(10));
    addHistory(storage, QStringLiteral("https://week.example/"), noon(3));
    addHistory(storage, QStringLiteral("https://yesterday.example/"), noon(1));
    HistoryModel model(storage);
    model.visit(QStringLiteral("https://today.example/"));
    QCOMPARE(model.roleNames().value(roleId(HistoryModel::Role::DateGroup)),
             QByteArrayLiteral("dateGroup"));
    QList<int> groups;
    for (int row = 0; row < model.rowCount(); ++row) {
        groups.append(role(model, row, roleId(HistoryModel::Role::DateGroup)).toInt());
    }
    QCOMPARE(groups, (QList<int>{DateGroup::Today, DateGroup::Yesterday, DateGroup::LastSevenDays,
                                 DateGroup::LastThirtyDays, DateGroup::Older}));
    QCOMPARE(int(DateGroup::of(QDateTime::currentMSecsSinceEpoch())), int(DateGroup::Today));
    QCOMPARE(int(DateGroup::of(qint64(0))), int(DateGroup::Older));
}

void tst_historymodel::markedRoles()
{
    QTemporaryDir dir;
    Storage storage(dir.path());
    HistoryModel model(storage);
    model.visit(QStringLiteral("https://untitled.example/"));
    model.visit(QStringLiteral("https://tags.example/?a&b"), QStringLiteral("<i>Tags</i> & more"));
    const int title = roleId(HistoryModel::Role::MarkedTitle);
    const int url = roleId(HistoryModel::Role::MarkedUrl);
    QCOMPARE(model.roleNames().value(title), QByteArrayLiteral("markedTitle"));
    QCOMPARE(model.roleNames().value(url), QByteArrayLiteral("markedUrl"));
    QCOMPARE(role(model, 0, title).toString(),
             QStringLiteral("&lt;i&gt;Tags&lt;/i&gt; &amp; more"));
    QCOMPARE(role(model, 0, url).toString(), QStringLiteral("https://tags.example/?a&amp;b"));

    model.setSearchTerm(QStringLiteral("TAGS"));
    QCOMPARE(model.rowCount(), 1);
    QCOMPARE(role(model, 0, title).toString(),
             QStringLiteral("&lt;i&gt;<b>Tags</b>&lt;/i&gt; &amp; more"));
    QCOMPARE(role(model, 0, url).toString(),
             QStringLiteral("https://<b>tags</b>.example/?a&amp;b"));

    model.setSearchTerm(QStringLiteral("untitled"));
    QCOMPARE(role(model, 0, title).toString(), QStringLiteral("https://<b>untitled</b>.example/"));
}

void tst_historymodel::visitMovesRow()
{
    QTemporaryDir dir;
    Storage storage(dir.path());
    HistoryModel model(storage);
    model.visit(QStringLiteral("https://a.example/"), QStringLiteral("A"));
    model.visit(QStringLiteral("https://b.example/"));
    model.visit(QStringLiteral("https://c.example/"));
    const qint64 before =
        role(model, 0, roleId(HistoryModel::Role::Date)).toDateTime().toMSecsSinceEpoch();
    QSignalSpy resetSpy(&model, &HistoryModel::modelReset);
    QSignalSpy movedSpy(&model, &HistoryModel::rowsMoved);
    QSignalSpy insertedSpy(&model, &HistoryModel::rowsInserted);
    QSignalSpy removedSpy(&model, &HistoryModel::rowsRemoved);
    QSignalSpy changedSpy(&model, &HistoryModel::dataChanged);
    QSignalSpy countSpy(&model, &HistoryModel::countChanged);
    QSignalSpy pagesSpy(&model, &HistoryModel::pageCountChanged);

    model.visit(QStringLiteral("https://a.example/"), QStringLiteral("A again"));
    QCOMPARE(resetSpy.count(), 0);
    QCOMPARE(movedSpy.count(), 1);
    QCOMPARE(movedSpy.at(0).at(1).toInt(), 2);
    QCOMPARE(movedSpy.at(0).at(4).toInt(), 0);
    QCOMPARE(insertedSpy.count(), 0);
    QCOMPARE(removedSpy.count(), 0);
    QCOMPARE(changedSpy.count(), 1);
    QCOMPARE(changedSpy.at(0).at(0).toModelIndex().row(), 0);
    QCOMPARE(countSpy.count(), 0);
    QCOMPARE(pagesSpy.count(), 0);
    QCOMPARE(model.count(), 3);
    QCOMPARE(role(model, 0, roleId(HistoryModel::Role::Url)).toString(),
             QStringLiteral("https://a.example/"));
    QCOMPARE(role(model, 0, roleId(HistoryModel::Role::Title)).toString(),
             QStringLiteral("A again"));
    QCOMPARE(role(model, 0, roleId(HistoryModel::Role::VisitCount)).toInt(), 2);
    QVERIFY(role(model, 0, roleId(HistoryModel::Role::Date)).toDateTime().toMSecsSinceEpoch() >
            before);
    QCOMPARE(shown(model), reloaded(storage));

    model.visit(QStringLiteral("https://a.example/"));
    QCOMPARE(movedSpy.count(), 1);
    QCOMPARE(changedSpy.count(), 2);
    QCOMPARE(role(model, 0, roleId(HistoryModel::Role::VisitCount)).toInt(), 3);
    QCOMPARE(role(model, 0, roleId(HistoryModel::Role::Title)).toString(),
             QStringLiteral("A again"));
    QCOMPARE(shown(model), reloaded(storage));

    model.visit(QStringLiteral("https://d.example/"), QStringLiteral("D"));
    QCOMPARE(resetSpy.count(), 0);
    QCOMPARE(insertedSpy.count(), 1);
    QCOMPARE(insertedSpy.at(0).at(1).toInt(), 0);
    QCOMPARE(countSpy.count(), 1);
    QCOMPARE(model.count(), 4);
    QCOMPARE(model.pageCount(), 4);
    QCOMPARE(pagesSpy.count(), 1);
    QCOMPARE(shown(model), reloaded(storage));

    model.remove(0);
    QCOMPARE(rowsInDatabase(storage), 3);
    QCOMPARE(shown(model), reloaded(storage));
}

void tst_historymodel::visitPastFetchedRows()
{
    QTemporaryDir dir;
    Storage storage(dir.path());
    addPages(storage, HistoryModel::FetchSize + 5, 1000);
    HistoryModel model(storage);
    QCOMPARE(model.count(), HistoryModel::FetchSize);
    QSignalSpy resetSpy(&model, &HistoryModel::modelReset);
    QSignalSpy insertedSpy(&model, &HistoryModel::rowsInserted);
    QSignalSpy pagesSpy(&model, &HistoryModel::pageCountChanged);

    model.visit(QStringLiteral("https://page0.example/"));
    QCOMPARE(insertedSpy.count(), 1);
    QCOMPARE(pagesSpy.count(), 0);
    QCOMPARE(model.count(), HistoryModel::FetchSize + 1);
    QCOMPARE(model.pageCount(), HistoryModel::FetchSize + 5);
    QCOMPARE(role(model, 0, roleId(HistoryModel::Role::Title)).toString(),
             QStringLiteral("Page 0"));
    QCOMPARE(role(model, 0, roleId(HistoryModel::Role::VisitCount)).toInt(), 2);
    QCOMPARE(role(model, 0, roleId(HistoryModel::Role::Favicon)).toString(),
             QStringLiteral("icon0.png"));

    model.visit(QStringLiteral("https://new.example/"));
    QCOMPARE(model.count(), HistoryModel::FetchSize + 2);
    QCOMPARE(model.pageCount(), HistoryModel::FetchSize + 6);
    QCOMPARE(pagesSpy.count(), 1);

    model.fetchMore(QModelIndex());
    QCOMPARE(resetSpy.count(), 0);
    QCOMPARE(model.count(), HistoryModel::FetchSize + 6);
    QCOMPARE(shown(model), whole(storage));
}

void tst_historymodel::fetchesOlderPages()
{
    QTemporaryDir dir;
    Storage storage(dir.path());
    addPages(storage, 2 * HistoryModel::FetchSize, 1000);
    for (int i = 0; i < 3; ++i) {
        addHistory(storage, QStringLiteral("https://tied%1.example/").arg(i),
                   1000 + HistoryModel::FetchSize);
    }
    HistoryModel model(storage);
    QSignalSpy insertedSpy(&model, &HistoryModel::rowsInserted);
    QSignalSpy countSpy(&model, &HistoryModel::countChanged);
    QCOMPARE(model.count(), HistoryModel::FetchSize);
    QVERIFY(model.canFetchMore(QModelIndex()));
    QVERIFY(!model.canFetchMore(model.index(0, 0)));

    model.fetchMore(QModelIndex());
    QCOMPARE(insertedSpy.count(), 1);
    QCOMPARE(insertedSpy.at(0).at(1).toInt(), HistoryModel::FetchSize);
    QCOMPARE(insertedSpy.at(0).at(2).toInt(), 2 * HistoryModel::FetchSize - 1);
    QCOMPARE(countSpy.count(), 1);
    QVERIFY(model.canFetchMore(QModelIndex()));
    model.fetchMore(QModelIndex());
    QCOMPARE(model.count(), 2 * HistoryModel::FetchSize + 3);
    QVERIFY(!model.canFetchMore(QModelIndex()));
    QCOMPARE(shown(model), whole(storage));

    model.fetchMore(QModelIndex());
    QCOMPARE(insertedSpy.count(), 2);
}

void tst_historymodel::fetchesOlderMatches()
{
    QTemporaryDir dir;
    Storage storage(dir.path());
    addPages(storage, HistoryModel::FetchSize + 5, 2000);
    for (int i = 0; i < 5; ++i) {
        addHistory(storage, QStringLiteral("https://other%1.example/").arg(i), 1000 + i);
    }
    HistoryModel model(storage);
    model.setSearchTerm(QStringLiteral("page"));
    QCOMPARE(model.count(), HistoryModel::FetchSize);
    model.fetchMore(QModelIndex());
    QCOMPARE(model.count(), HistoryModel::FetchSize + 5);
    QVERIFY(!model.canFetchMore(QModelIndex()));
    QCOMPARE(role(model, model.count() - 1, roleId(HistoryModel::Role::Url)).toString(),
             QStringLiteral("https://page0.example/"));
}

void tst_historymodel::prunesLastFetchedRow()
{
    QTemporaryDir dir;
    Storage storage(dir.path());
    addPages(storage, HistoryModel::MaxEntries, 1000);
    HistoryModel model(storage);
    while (model.canFetchMore(QModelIndex())) {
        model.fetchMore(QModelIndex());
    }
    QCOMPARE(model.count(), HistoryModel::MaxEntries);
    QSignalSpy countSpy(&model, &HistoryModel::countChanged);
    QSignalSpy removedSpy(&model, &HistoryModel::rowsRemoved);

    model.visit(QStringLiteral("https://new.example/"));
    QCOMPARE(model.count(), HistoryModel::MaxEntries);
    QCOMPARE(countSpy.count(), 0);
    QCOMPARE(removedSpy.count(), 1);
    QCOMPARE(removedSpy.at(0).at(1).toInt(), HistoryModel::MaxEntries);
    QCOMPARE(shown(model), whole(storage));
}

void tst_historymodel::visitWhileSearching()
{
    QTemporaryDir dir;
    Storage storage(dir.path());
    addPages(storage, 30, 1000);
    HistoryModel model(storage);
    model.setSearchTerm(QStringLiteral("page1"));
    QSignalSpy pagesSpy(&model, &HistoryModel::pageCountChanged);

    model.visit(QStringLiteral("https://page2.example/"));
    QCOMPARE(shown(model), reloaded(storage, QStringLiteral("page1")));
    model.visit(QStringLiteral("https://page12.example/"));
    QCOMPARE(role(model, 0, roleId(HistoryModel::Role::Url)).toString(),
             QStringLiteral("https://page12.example/"));
    QCOMPARE(shown(model), reloaded(storage, QStringLiteral("page1")));
    model.visit(QStringLiteral("https://new.example/page1"));
    QCOMPARE(shown(model), reloaded(storage, QStringLiteral("page1")));
    QCOMPARE(model.pageCount(), 31);
    QCOMPARE(pagesSpy.count(), 1);

    model.setSearchTerm(QString());
    QCOMPARE(shown(model), reloaded(storage));
}

void tst_historymodel::visitBelowFutureRows()
{
    QTemporaryDir dir;
    Storage storage(dir.path());
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    const qint64 minute = qint64(60) * 1000;
    addHistory(storage, QStringLiteral("https://future.example/"), now + minute * 60 * 24);
    addHistory(storage, QStringLiteral("https://past.example/"), now - minute);
    HistoryModel model(storage);
    model.visit(QStringLiteral("https://past.example/"));
    model.visit(QStringLiteral("https://new.example/"));
    QCOMPARE(role(model, 0, roleId(HistoryModel::Role::Url)).toString(),
             QStringLiteral("https://future.example/"));
    QCOMPARE(role(model, 1, roleId(HistoryModel::Role::Url)).toString(),
             QStringLiteral("https://new.example/"));
    QCOMPARE(shown(model), reloaded(storage));
}

void tst_historymodel::prunesDuringSession()
{
    QTemporaryDir dir;
    Storage storage(dir.path());
    addPages(storage, HistoryModel::MaxEntries - 3, 1000);
    HistoryModel model(storage);
    QSignalSpy resetSpy(&model, &HistoryModel::modelReset);
    QSignalSpy pagesSpy(&model, &HistoryModel::pageCountChanged);
    for (int i = 0; i < 10; ++i) {
        model.visit(QStringLiteral("https://session%1.example/").arg(i));
        QVERIFY(rowsInDatabase(storage) <= HistoryModel::MaxEntries);
        QCOMPARE(model.pageCount(), rowsInDatabase(storage));
    }
    QCOMPARE(rowsInDatabase(storage), HistoryModel::MaxEntries);
    QCOMPARE(pagesSpy.count(), 3);
    QCOMPARE(resetSpy.count(), 0);
    QCOMPARE(role(model, 0, roleId(HistoryModel::Role::Url)).toString(),
             QStringLiteral("https://session9.example/"));
    QCOMPARE(model.allEntries().last().url, QStringLiteral("https://page7.example/"));
    while (model.canFetchMore(QModelIndex())) {
        model.fetchMore(QModelIndex());
    }
    QCOMPARE(shown(model), whole(storage));
    model.visit(QStringLiteral("https://page100.example/"));
    QCOMPARE(rowsInDatabase(storage), HistoryModel::MaxEntries);
    QCOMPARE(model.allEntries().last().url, QStringLiteral("https://page7.example/"));
}

void tst_historymodel::prunesTiedRows()
{
    QTemporaryDir dir;
    Storage storage(dir.path());
    {
        QSqlQuery query(storage.database());
        QVERIFY(query.exec(QStringLiteral("BEGIN")));
        for (int i = 0; i < HistoryModel::MaxEntries; ++i) {
            addHistory(storage, QStringLiteral("https://tied%1.example/").arg(i), 1000);
        }
        QVERIFY(query.exec(QStringLiteral("COMMIT")));
    }
    HistoryModel model(storage);
    model.visit(QStringLiteral("https://new.example/"));
    QCOMPARE(rowsInDatabase(storage), HistoryModel::MaxEntries);
    while (model.canFetchMore(QModelIndex())) {
        model.fetchMore(QModelIndex());
    }
    QCOMPARE(shown(model), whole(storage));
}

void tst_historymodel::tellsEveryWrite()
{
    QTemporaryDir dir;
    Storage storage(dir.path());
    addPages(storage, HistoryModel::FetchSize + 5, 1000);
    HistoryModel model(storage);
    QSignalSpy changedSpy(&model, &HistoryModel::entriesChanged);
    QSignalSpy rowSpy(&model, &HistoryModel::dataChanged);
    const QString hidden = QStringLiteral("https://page0.example/");

    model.updateTitle(hidden, QStringLiteral("Renamed"));
    QCOMPARE(changedSpy.count(), 1);
    QCOMPARE(rowSpy.count(), 0);
    model.updateTitle(hidden, QStringLiteral("Renamed"));
    model.updateTitle(QStringLiteral("https://missing.example/"), QStringLiteral("Nope"));
    QCOMPARE(changedSpy.count(), 1);
    model.updateFavicon(hidden, QStringLiteral("new.png"));
    QCOMPARE(changedSpy.count(), 2);
    model.updateFavicon(hidden, QStringLiteral("new.png"));
    QCOMPARE(changedSpy.count(), 2);
    QCOMPARE(model.allEntries().last().title, QStringLiteral("Renamed"));
    QCOMPARE(model.allEntries().last().favicon, QStringLiteral("new.png"));

    model.visit(QStringLiteral("https://new.example/"));
    QCOMPARE(changedSpy.count(), 3);
    model.remove(0);
    QCOMPARE(changedSpy.count(), 4);
    model.removeUrl(hidden);
    QCOMPARE(changedSpy.count(), 5);
    model.clearSince(0);
    QCOMPARE(changedSpy.count(), 6);
    model.setSearchTerm(QStringLiteral("page"));
    QCOMPARE(changedSpy.count(), 6);
}

QTEST_GUILESS_MAIN(tst_historymodel)
#include "tst_historymodel.moc"
