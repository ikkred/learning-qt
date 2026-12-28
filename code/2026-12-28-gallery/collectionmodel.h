#ifndef COLLECTIONMODEL_H
#define COLLECTIONMODEL_H

#include <QAbstractListModel>
#include <QDateTime>
#include <QHash>
#include <QList>
#include <QPixmap>
#include <QStringList>

// 一条收藏：叫啥、图在哪、什么标签、几颗星、哪天收的
struct CollectionItem
{
    QString name;
    QString path;
    QStringList tags;
    int rating = 0;
    QDateTime added;
};

// 自己写的模型：QListView 只负责问“第几行显示什么”，数据全在这儿
class CollectionModel : public QAbstractListModel
{
    Q_OBJECT

public:
    // Qt::UserRole 之后才是自己用的角色，前面那些是 Qt 定好的
    enum Role {
        NameRole = Qt::UserRole + 1,
        PathRole,
        TagsRole,
        RatingRole,
        AddedRole,
    };

    explicit CollectionModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    bool setData(const QModelIndex &index, const QVariant &value, int role) override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;

    void addItem(const CollectionItem &item);
    void removeAt(int row);
    CollectionItem itemAt(int row) const;
    bool containsPath(const QString &path) const;

    bool saveToFile(const QString &path) const;
    bool loadFromFile(const QString &path);

private:
    QPixmap thumbnail(const QString &path) const;

    QList<CollectionItem> m_items;
    // 缩略图缓存：滚动的时候别一遍遍重新解码大图
    mutable QHash<QString, QPixmap> m_thumbs;
};

#endif // COLLECTIONMODEL_H
