// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#include "PageDocument.h"

#include <QUrl>
#include <QVariantMap>

namespace Salama {

namespace {

const QString Message = QStringLiteral("salama:document");

const char *const ScriptTemplate = R"((function () {
    "use strict";
    function tell(event) {
        var page = event.target;
        if (page.defaultView === content && (event.type !== "pageshow" || event.persisted)) {
            sendAsyncMessage("%1", { address: page.documentURI });
        }
    }
    addEventListener("DOMWindowCreated", tell, true);
    addEventListener("pageshow", tell, true);
})();
)";

}

QString PageDocument::script() const
{
    return QString::fromUtf8(ScriptTemplate).arg(Message);
}

QString PageDocument::scriptUrl() const
{
    return QStringLiteral("data:application/javascript;charset=utf-8,") +
           QString::fromLatin1(QUrl::toPercentEncoding(script()));
}

QString PageDocument::message() const
{
    return Message;
}

bool PageDocument::isError(const QVariant &data)
{
    const QString address = data.toMap().value(QStringLiteral("address")).toString();
    return address.startsWith(QLatin1String("about:")) && address != QLatin1String("about:blank");
}

}
