#include "collectionmodel.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>

CollectionModel::CollectionModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int CollectionModel::rowCount(const QModelIndex &parent) const
{
    // 列表模型只有顶层，有 parent 就当没有子项
    if (parent.isValid())
        return 0;
    return m_items.size();
}

QVariant CollectionModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_items.size())
        return {};

    const CollectionItem &it = m_items.at(index.row());
    switch (role) {
    case Qt::DisplayRole:
    case NameRole:
        return it.name;
    case Qt::DecorationRole:
        return thumbnail(it.path);
    case Qt::ToolTipRole:
        return QStringLiteral("%1\n%2").arg(it.name, it.path);
    case PathRole:
        return it.path;
    case TagsRole:
        return it.tags.join(QStringLiteral(","));
    case RatingRole:
        return it.rating;
    case AddedRole:
        return it.added;
    default:
        return {};
    }
}

bool CollectionModel::setData(const QModelIndex &index, const QVariant &value, int role)
{
    if (!index.isValid() || index.row() >= m_items.size())
        return false;

    CollectionItem &it = m_items[index.row()];
    switch (role) {
    case NameRole: {
        const QString name = value.toString().trimmed();
        if (name.isEmpty() || name == it.name)
            return false;
        it.name = name;
        break;
    }
    case RatingRole: {
        const int r = qBound(0, value.toInt(), 5);
        if (r == it.rating)
            return false;
        it.rating = r;
        break;
    }
    case TagsRole: {
        // 全角逗号也算分隔符，手打的时候谁管这个
        QString s = value.toString();
        s.replace(QStringLiteral("，"), QStringLiteral(","));
        QStringList tags;
        for (const QString &t : s.split(QStringLiteral(","), Qt::SkipEmptyParts)) {
            const QString one = t.trimmed();
            if (!one.isEmpty())
                tags << one;
        }
        if (tags == it.tags)
            return false;
        it.tags = tags;
        break;
    }
    default:
        return false;
    }

    // 改了记得喊一声，不喊视图不刷新（第 30 篇里强调过这个）
    emit dataChanged(index, index, { role });
    return true;
}

Qt::ItemFlags CollectionModel::flags(const QModelIndex &index) const
{
    if (!index.isValid())
        return Qt::NoItemFlags;
    return Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsEditable;
}

void CollectionModel::addItem(const CollectionItem &item)
{
    // beginInsertRows 和 endInsertRows 必须成对，中间不能插别的模型操作
    const int row = m_items.size();
    beginInsertRows(QModelIndex(), row, row);
    m_items.append(item);
    endInsertRows();
}

void CollectionModel::removeAt(int row)
{
    if (row < 0 || row >= m_items.size())
        return;

    beginRemoveRows(QModelIndex(), row, row);
    m_items.removeAt(row);
    endRemoveRows();
}

CollectionItem CollectionModel::itemAt(int row) const
{
    if (row < 0 || row >= m_items.size())
        return {};
    return m_items.at(row);
}

bool CollectionModel::containsPath(const QString &path) const
{
    for (const CollectionItem &it : m_items) {
        if (it.path == path)
            return true;
    }
    return false;
}

QPixmap CollectionModel::thumbnail(const QString &path) const
{
    auto cached = m_thumbs.constFind(path);
    if (cached != m_thumbs.constEnd())
        return cached.value();

    QPixmap pm(path);
    if (!pm.isNull())
        pm = pm.scaled(256, 256, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    m_thumbs.insert(path, pm); // 读失败也缓存起来，省得每次都去碰硬盘
    return pm;
}

bool CollectionModel::saveToFile(const QString &path) const
{
    QJsonArray arr;
    for (const CollectionItem &it : m_items) {
        QJsonObject o;
        o.insert(QStringLiteral("name"), it.name);
        o.insert(QStringLiteral("path"), it.path);
        o.insert(QStringLiteral("tags"), QJsonArray::fromStringList(it.tags));
        o.insert(QStringLiteral("rating"), it.rating);
        o.insert(QStringLiteral("added"), it.added.toString(Qt::ISODate));
        arr.append(o);
    }

    QDir().mkpath(QFileInfo(path).absolutePath());

    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return false;
    f.write(QJsonDocument(arr).toJson(QJsonDocument::Indented));
    f.close(); // 不关有时候没真正落盘，07 那个例子讲过
    return true;
}

bool CollectionModel::loadFromFile(const QString &path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return false;
    const QByteArray raw = f.readAll();
    f.close();

    QJsonParseError err{};
    const QJsonDocument doc = QJsonDocument::fromJson(raw, &err);
    if (err.error != QJsonParseError::NoError || !doc.isArray())
        return false;

    const QJsonArray arr = doc.array();
    QList<CollectionItem> items;
    for (const QJsonValue &v : arr) {
        const QJsonObject o = v.toObject();
        CollectionItem it;
        it.name = o.value(QStringLiteral("name")).toString();
        it.path = o.value(QStringLiteral("path")).toString();
        const QJsonArray tags = o.value(QStringLiteral("tags")).toArray();
        for (const QJsonValue &t : tags)
            it.tags << t.toString();
        it.rating = o.value(QStringLiteral("rating")).toInt();
        it.added = QDateTime::fromString(o.value(QStringLiteral("added")).toString(),
                                         Qt::ISODate);
        if (it.path.isEmpty())
            continue;
        if (it.name.isEmpty())
            it.name = QFileInfo(it.path).completeBaseName();
        items.append(it);
    }

    // 整表换掉用 beginResetModel，别自己去拼 insert 通知
    beginResetModel();
    m_items = items;
    m_thumbs.clear();
    endResetModel();
    return true;
}
