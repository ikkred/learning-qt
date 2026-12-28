#ifndef FILTERPROXY_H
#define FILTERPROXY_H

#include <QSortFilterProxyModel>

// 过滤代理：模型不动，只决定哪几行能露出来
class FilterProxy : public QSortFilterProxyModel
{
    Q_OBJECT

public:
    explicit FilterProxy(QObject *parent = nullptr);

    void setKeyword(const QString &key);

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;

private:
    QString m_key;
};

#endif // FILTERPROXY_H
