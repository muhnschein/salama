// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#include "ClosedTabModel.h"

#include "TabModel.h"
#include "TabPersistence.h"

#include <QDateTime>
#include <algorithm>

namespace Salama {

ClosedTabModel::ClosedTabModel(TabModel *tabs, TabPersistence *persistence)
    : QAbstractListModel(tabs)
    , m_tabs(tabs)
    , m_persistence(persistence)
{
    if (m_persistence != nullptr) {
        m_closed = m_persistence->loadClosedTabs();
    }
    for (const ClosedTab &closed : m_closed) {
        m_nextId = std::max(m_nextId, closed.id + 1);
    }
}

int ClosedTabModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return m_closed.count();
}

QVariant ClosedTabModel::data(const QModelIndex &index, int role) const
{
    if (index.row() < 0 || index.row() >= m_closed.count()) {
        return {};
    }
    const ClosedTab &closed = m_closed.at(index.row());
    switch (static_cast<Role>(role)) {
    case Role::ClosedId:
        return closed.id;
    case Role::Url:
        return closed.url;
    case Role::Title:
        return closed.title;
    case Role::Favicon:
        return closed.favicon;
    default:
        return {};
    }
}

QHash<int, QByteArray> ClosedTabModel::roleNames() const
{
    return {
        {roleId(Role::ClosedId), QByteArrayLiteral("closedId")},
        {roleId(Role::Url), QByteArrayLiteral("url")},
        {roleId(Role::Title), QByteArrayLiteral("title")},
        {roleId(Role::Favicon), QByteArrayLiteral("favicon")},
    };
}

int ClosedTabModel::count() const
{
    return m_closed.count();
}

const QList<ClosedTab> &ClosedTabModel::closedTabs() const
{
    return m_closed;
}

void ClosedTabModel::record(const Tab &tab)
{
    if (tab.url.isEmpty()) {
        return;
    }
    ClosedTab closed;
    closed.id = m_nextId++;
    closed.url = tab.url;
    closed.title = tab.title;
    closed.favicon = tab.favicon;
    closed.closedAt = QDateTime::currentMSecsSinceEpoch();

    beginInsertRows(QModelIndex(), 0, 0);
    m_closed.prepend(closed);
    endInsertRows();
    if (m_persistence != nullptr) {
        m_persistence->insertClosedTab(closed);
    }

    if (m_closed.count() > Limit) {
        const int last = m_closed.count() - 1;
        beginRemoveRows(QModelIndex(), Limit, last);
        while (m_closed.count() > Limit) {
            const ClosedTab dropped = m_closed.takeLast();
            if (m_persistence != nullptr) {
                m_persistence->removeClosedTab(dropped.id);
            }
        }
        endRemoveRows();
    }
    emit countChanged();
}

void ClosedTabModel::reopen(int row)
{
    if (row < 0 || row >= m_closed.count()) {
        return;
    }
    const ClosedTab closed = m_closed.at(row);
    beginRemoveRows(QModelIndex(), row, row);
    m_closed.removeAt(row);
    endRemoveRows();
    if (m_persistence != nullptr) {
        m_persistence->removeClosedTab(closed.id);
    }
    emit countChanged();

    const int tabId = m_tabs->newTab(closed.url);
    if (tabId > 0) {
        m_tabs->updateTitle(tabId, closed.title);
        m_tabs->updateFavicon(tabId, closed.favicon);
    }
}

void ClosedTabModel::clear()
{
    if (m_closed.isEmpty()) {
        return;
    }
    beginRemoveRows(QModelIndex(), 0, m_closed.count() - 1);
    m_closed.clear();
    endRemoveRows();
    if (m_persistence != nullptr) {
        m_persistence->removeAllClosedTabs();
    }
    emit countChanged();
}

void ClosedTabModel::clearSince(double since)
{
    const int before = m_closed.count();
    for (int row = m_closed.count() - 1; row >= 0; --row) {
        if (double(m_closed.at(row).closedAt) < since) {
            continue;
        }
        beginRemoveRows(QModelIndex(), row, row);
        const ClosedTab dropped = m_closed.takeAt(row);
        endRemoveRows();
        if (m_persistence != nullptr) {
            m_persistence->removeClosedTab(dropped.id);
        }
    }
    if (m_closed.count() != before) {
        emit countChanged();
    }
}

int ClosedTabModel::countSince(double since) const
{
    return int(std::count_if(m_closed.cbegin(), m_closed.cend(), [since](const ClosedTab &closed) {
        return double(closed.closedAt) >= since;
    }));
}

}
