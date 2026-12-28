#include "filterproxy.h"
#include "collectionmodel.h"

FilterProxy::FilterProxy(QObject *parent)
    : QSortFilterProxyModel(parent)
{
    setSortCaseSensitivity(Qt::CaseInsensitive);
}

void FilterProxy::setKeyword(const QString &key)
{
    // Qt 6.12 起 invalidateFilter() 已经标弃用了，改叫这两个一前一后
    beginFilterChange();
    m_key = key.trimmed();
    endFilterChange(Direction::Rows);
}

bool FilterProxy::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
    if (m_key.isEmpty())
        return true;

    const QModelIndex idx = sourceModel()->index(sourceRow, 0, sourceParent);
    const QString name = idx.data(CollectionModel::NameRole).toString();
    const QString tags = idx.data(CollectionModel::TagsRole).toString();
    const QString stars = QString::number(idx.data(CollectionModel::RatingRole).toInt());

    return name.contains(m_key, Qt::CaseInsensitive)
        || tags.contains(m_key, Qt::CaseInsensitive)
        || stars == m_key;
}
