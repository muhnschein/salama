// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#include "engine/PageClipboard.h"

#include <QtTest>

using Salama::PageClipboard;

class tst_pageclipboard : public QObject
{
    Q_OBJECT

private slots:
    void namesTheEngineListensTo();
    void siteIsNamedByItsHost();
};

void tst_pageclipboard::namesTheEngineListensTo()
{
    const PageClipboard clipboard;
    QCOMPARE(clipboard.readTopic(), QStringLiteral("clipboard:getdata"));
    QCOMPARE(clipboard.textTopic(), QStringLiteral("embedui:clipboard"));
    QCOMPARE(clipboard.askMessage(), QStringLiteral("embed:clipboardreadpaste"));
    QCOMPARE(clipboard.answerMessage(), QStringLiteral("embedui:clipboardreadpasteresponse"));
}

void tst_pageclipboard::siteIsNamedByItsHost()
{
    QCOMPARE(PageClipboard::hostOf(QStringLiteral("https://notes.example")),
             QStringLiteral("notes.example"));
    QCOMPARE(PageClipboard::hostOf(QStringLiteral("https://notes.example:8443")),
             QStringLiteral("notes.example"));
}

QTEST_GUILESS_MAIN(tst_pageclipboard)
#include "tst_pageclipboard.moc"
