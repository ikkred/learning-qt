#include "itemdelegate.h"
#include "collectionmodel.h"

#include <QFontMetrics>
#include <QPainter>
#include <QSpinBox>
#include <QStyle>

namespace {
constexpr int kImgHeight = 104; // 缩略图那块留多高
}

ItemDelegate::ItemDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
{
}

void ItemDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option,
                         const QModelIndex &index) const
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    const QRect r = option.rect.adjusted(3, 3, -3, -3);
    const bool selected = option.state & QStyle::State_Selected;

    // 底板
    painter->setPen(Qt::NoPen);
    painter->setBrush(selected ? QColor(QStringLiteral("#dbeafe"))
                               : QColor(QStringLiteral("#fafafa")));
    painter->drawRoundedRect(r, 8, 8);

    // 缩略图：等比缩放后摆中间，别把图拉变形
    const QPixmap pm = qvariant_cast<QPixmap>(index.data(Qt::DecorationRole));
    const QRect imgRect(r.x() + 8, r.y() + 8, r.width() - 16, kImgHeight);
    if (!pm.isNull()) {
        const QPixmap scaled = pm.scaled(imgRect.size(), Qt::KeepAspectRatio,
                                         Qt::SmoothTransformation);
        const QPoint at(imgRect.center().x() - scaled.width() / 2,
                        imgRect.center().y() - scaled.height() / 2);
        painter->drawPixmap(at, scaled);
    } else {
        painter->setPen(QColor(QStringLiteral("#bbbbbb")));
        painter->drawText(imgRect, Qt::AlignCenter, QStringLiteral("读不出图"));
    }

    // 名字
    QFont nameFont = option.font;
    nameFont.setBold(true);
    painter->setFont(nameFont);
    painter->setPen(QColor(QStringLiteral("#222222")));
    const QFontMetrics nameFm(nameFont);
    const QRect nameRect(r.x() + 8, imgRect.bottom() + 6, r.width() - 16, 20);
    painter->drawText(nameRect, Qt::AlignHCenter | Qt::AlignVCenter,
                      nameFm.elidedText(index.data(CollectionModel::NameRole).toString(),
                                        Qt::ElideRight, nameRect.width()));

    // 星星：几颗实心几颗空心，直接拿字符画的，省得再去找图标
    const int rating = index.data(CollectionModel::RatingRole).toInt();
    QString stars;
    for (int i = 0; i < 5; ++i)
        stars += (i < rating) ? QChar(0x2605) : QChar(0x2606); // ★ / ☆
    const QRect starRect(r.x() + 8, nameRect.bottom() + 2, r.width() - 16, 18);
    painter->setPen(QColor(QStringLiteral("#f59e0b")));
    painter->drawText(starRect, Qt::AlignHCenter | Qt::AlignVCenter, stars);

    // 标签小胶囊
    QString tags = index.data(CollectionModel::TagsRole).toString();
    tags.replace(QLatin1Char(','), QStringLiteral(" / "));
    if (!tags.isEmpty()) {
        QFont tagFont = option.font;
        tagFont.setPointSizeF(option.font.pointSizeF() - 1.0);
        painter->setFont(tagFont);
        const QFontMetrics tagFm(tagFont);
        const QString text = tagFm.elidedText(tags, Qt::ElideRight, r.width() - 24);
        const int w = tagFm.horizontalAdvance(text) + 14;
        const QRect pill(r.center().x() - w / 2, starRect.bottom() + 2, w, 18);
        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor(QStringLiteral("#e5e7eb")));
        painter->drawRoundedRect(pill, 9, 9);
        painter->setPen(QColor(QStringLiteral("#4b5563")));
        painter->drawText(pill, Qt::AlignCenter, text);
    }

    painter->restore();
}

QSize ItemDelegate::sizeHint(const QStyleOptionViewItem &option,
                             const QModelIndex &index) const
{
    Q_UNUSED(option);
    Q_UNUSED(index);
    // 8+104+6+20+2+18+2+18 再加点边距，凑个整
    return QSize(168, 196);
}

QWidget *ItemDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &option,
                                    const QModelIndex &index) const
{
    Q_UNUSED(option);
    Q_UNUSED(index);
    auto *spin = new QSpinBox(parent);
    spin->setRange(0, 5);
    spin->setSuffix(QStringLiteral(" 星"));
    return spin;
}

void ItemDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
    if (auto *spin = qobject_cast<QSpinBox *>(editor))
        spin->setValue(index.data(CollectionModel::RatingRole).toInt());
}

void ItemDelegate::setModelData(QWidget *editor, QAbstractItemModel *model,
                                const QModelIndex &index) const
{
    if (auto *spin = qobject_cast<QSpinBox *>(editor))
        model->setData(index, spin->value(), CollectionModel::RatingRole);
}

void ItemDelegate::updateEditorGeometry(QWidget *editor, const QStyleOptionViewItem &option,
                                        const QModelIndex &index) const
{
    Q_UNUSED(index);
    // 就摆在星星那一行上，别糊在缩略图中间
    editor->setGeometry(QRect(option.rect.center().x() - 46,
                              option.rect.y() + 134, 92, 24));
}
