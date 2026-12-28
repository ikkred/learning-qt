#include "mainwindow.h"

#include "collectionmodel.h"
#include "filterproxy.h"
#include "itemdelegate.h"
#include "previewdialog.h"

#include <QAction>
#include <QCloseEvent>
#include <QDateTime>
#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QMenu>
#include <QMessageBox>
#include <QMimeData>
#include <QPersistentModelIndex>
#include <QSettings>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTimer>
#include <QToolBar>
#include <QUrl>
#include <QVBoxLayout>

namespace {

QStringList imageFileNames()
{
    return { QStringLiteral("*.png"), QStringLiteral("*.jpg"), QStringLiteral("*.jpeg"),
             QStringLiteral("*.bmp"), QStringLiteral("*.gif"), QStringLiteral("*.webp") };
}

// 只扫一层，不递归，够用了
QStringList imagesInDir(const QString &dir)
{
    QStringList out;
    const QFileInfoList list = QDir(dir).entryInfoList(imageFileNames(), QDir::Files, QDir::Name);
    for (const QFileInfo &fi : list)
        out << fi.absoluteFilePath();
    return out;
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("我的图片收藏馆"));
    resize(980, 640);
    setAcceptDrops(true); // 拖图进窗口就收下

    m_model = new CollectionModel(this);
    m_proxy = new FilterProxy(this);
    m_proxy->setSourceModel(m_model);
    m_proxy->sort(0);

    buildUi();

    // 上次存的收藏直接读回来，重启还在，这是验收里写的一条
    if (QFile::exists(dataFile()))
        m_model->loadFromFile(dataFile());

    loadSettings();
    updateStatus();

    // 一变就落盘。忘了按保存结果重启全没了，太亏
    connect(m_model, &QAbstractItemModel::rowsInserted, this, [this] {
        saveCollection();
        updateStatus();
    });
    connect(m_model, &QAbstractItemModel::rowsRemoved, this, [this] {
        saveCollection();
        updateStatus();
    });
    connect(m_model, &QAbstractItemModel::dataChanged, this, [this] { saveCollection(); });
    connect(m_model, &QAbstractItemModel::modelReset, this, [this] { updateStatus(); });
}

void MainWindow::buildUi()
{
    QToolBar *bar = addToolBar(QStringLiteral("工具栏"));
    bar->setMovable(false);

    QAction *addImgAct = bar->addAction(QStringLiteral("添加图片"));
    QAction *addDirAct = bar->addAction(QStringLiteral("添加目录"));
    bar->addSeparator();
    QAction *delAct = bar->addAction(QStringLiteral("取消收藏"));
    bar->addSeparator();
    QAction *importAct = bar->addAction(QStringLiteral("导入 JSON"));
    QAction *exportAct = bar->addAction(QStringLiteral("导出 JSON"));

    connect(addImgAct, &QAction::triggered, this, &MainWindow::addImages);
    connect(addDirAct, &QAction::triggered, this, &MainWindow::addFolder);
    connect(delAct, &QAction::triggered, this, &MainWindow::removeCurrent);
    connect(importAct, &QAction::triggered, this, &MainWindow::importJson);
    connect(exportAct, &QAction::triggered, this, &MainWindow::exportJson);

    m_search = new QLineEdit(this);
    m_search->setPlaceholderText(QStringLiteral("按名字 / 标签 / 星级搜，比如 猫 或者 5"));
    m_search->setClearButtonEnabled(true);

    m_view = new QListView(this);
    m_view->setModel(m_proxy);
    m_view->setItemDelegate(new ItemDelegate(this));
    m_view->setViewMode(QListView::IconMode);
    m_view->setMovement(QListView::Static); // 图标别被拖得满地跑
    m_view->setResizeMode(QListView::Adjust);
    m_view->setGridSize(QSize(174, 202));
    m_view->setIconSize(QSize(128, 128));
    m_view->setWordWrap(true);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->setContextMenuPolicy(Qt::CustomContextMenu);
    // 编辑只从右键菜单进，双击留给“看大图”
    m_view->setEditTriggers(QAbstractItemView::NoEditTriggers);

    connect(m_view, &QListView::doubleClicked, this, &MainWindow::openPreview);
    connect(m_view, &QListView::customContextMenuRequested,
            this, &MainWindow::showContextMenu);
    connect(m_search, &QLineEdit::textChanged, this, [this](const QString &text) {
        m_proxy->setKeyword(text);
        updateStatus();
    });

    m_status = new QLabel(this);

    auto *central = new QWidget(this);
    auto *layout = new QVBoxLayout(central);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->addWidget(m_search);
    layout->addWidget(m_view, 1);
    setCentralWidget(central);

    statusBar()->addWidget(m_status);
}

void MainWindow::addImages()
{
    const QStringList files = QFileDialog::getOpenFileNames(
        this, QStringLiteral("挑几张图"), m_lastDir,
        QStringLiteral("图片 (*.png *.jpg *.jpeg *.bmp *.gif *.webp);;所有文件 (*.*)"));
    if (files.isEmpty())
        return;

    m_lastDir = QFileInfo(files.first()).absolutePath();
    addFiles(files);
}

void MainWindow::addFolder()
{
    const QString dir = QFileDialog::getExistingDirectory(
        this, QStringLiteral("选个装图的文件夹"), m_lastDir);
    if (dir.isEmpty())
        return;

    m_lastDir = dir;
    addFiles(imagesInDir(dir));
}

void MainWindow::addFiles(const QStringList &files)
{
    int added = 0;
    int skipped = 0;
    for (const QString &f : files) {
        if (m_model->containsPath(f)) {
            ++skipped; // 同一个路径加过就不再塞一遍
            continue;
        }
        CollectionItem it;
        it.path = f;
        it.name = QFileInfo(f).completeBaseName();
        it.added = QDateTime::currentDateTime();
        m_model->addItem(it);
        ++added;
    }

    statusBar()->showMessage(QStringLiteral("加了 %1 张，跳过重复 %2 张")
                                 .arg(added).arg(skipped), 4000);
}

void MainWindow::removeCurrent()
{
    const int row = currentSourceRow();
    if (row < 0) {
        statusBar()->showMessage(QStringLiteral("先点一张再删"), 3000);
        return;
    }

    const auto ret = QMessageBox::question(this, QStringLiteral("取消收藏"),
                                           QStringLiteral("把它从收藏里拿掉？硬盘上的原图不动。"));
    if (ret != QMessageBox::Yes)
        return;

    m_model->removeAt(row);
}

void MainWindow::importJson()
{
    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("导入一份收藏"), m_lastDir, QStringLiteral("JSON (*.json)"));
    if (path.isEmpty())
        return;

    m_lastDir = QFileInfo(path).absolutePath();
    if (m_model->loadFromFile(path))
        statusBar()->showMessage(QStringLiteral("导进来了 %1 条").arg(m_model->rowCount()), 4000);
    else
        QMessageBox::warning(this, QStringLiteral("读不了"),
                             QStringLiteral("这个 JSON 我没解析出来，看看是不是格式不对"));
}

void MainWindow::exportJson()
{
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出一份收藏"),
        QDir(m_lastDir).filePath(QStringLiteral("collection-export.json")),
        QStringLiteral("JSON (*.json)"));
    if (path.isEmpty())
        return;

    if (m_model->saveToFile(path))
        statusBar()->showMessage(QStringLiteral("导到 %1").arg(path), 4000);
    else
        QMessageBox::warning(this, QStringLiteral("写不进去"), QStringLiteral("换个地方试试"));
}

void MainWindow::openPreview(const QModelIndex &proxyIndex)
{
    const QString path = proxyIndex.data(CollectionModel::PathRole).toString();
    if (path.isEmpty())
        return;

    PreviewDialog dlg(path, this);
    dlg.exec();
}

void MainWindow::showContextMenu(const QPoint &pos)
{
    const QModelIndex proxyIdx = m_view->indexAt(pos);
    if (!proxyIdx.isValid())
        return;

    m_view->setCurrentIndex(proxyIdx);

    QMenu menu(this);
    QAction *previewAct = menu.addAction(QStringLiteral("看大图"));
    QAction *renameAct = menu.addAction(QStringLiteral("改名"));
    QAction *tagsAct = menu.addAction(QStringLiteral("改标签"));
    QAction *rateAct = menu.addAction(QStringLiteral("给星星（弹编辑框）"));
    menu.addSeparator();
    QAction *removeAct = menu.addAction(QStringLiteral("取消收藏"));

    QAction *chosen = menu.exec(m_view->viewport()->mapToGlobal(pos));
    if (!chosen)
        return;

    const QModelIndex sourceIdx = m_model->index(m_proxy->mapToSource(proxyIdx).row(), 0);

    if (chosen == previewAct) {
        openPreview(proxyIdx);
    } else if (chosen == renameAct) {
        bool ok = false;
        const QString name = QInputDialog::getText(
            this, QStringLiteral("改名"), QStringLiteral("新名字"), QLineEdit::Normal,
            sourceIdx.data(CollectionModel::NameRole).toString(), &ok);
        if (ok)
            m_model->setData(sourceIdx, name, CollectionModel::NameRole);
    } else if (chosen == tagsAct) {
        bool ok = false;
        const QString tags = QInputDialog::getText(
            this, QStringLiteral("改标签"), QStringLiteral("几个标签用逗号隔开"),
            QLineEdit::Normal, sourceIdx.data(CollectionModel::TagsRole).toString(), &ok);
        if (ok)
            m_model->setData(sourceIdx, tags, CollectionModel::TagsRole);
    } else if (chosen == rateAct) {
        // 走 delegate 的 createEditor，外面弹 QSpinBox，试一下这条路通不通
        // 坑：菜单刚关，鼠标释放还会打到视图上，当场 edit() 会被立刻关掉，
        // 所以丢到事件循环下一轮再开
        const QPersistentModelIndex keep(proxyIdx);
        QTimer::singleShot(0, this, [this, keep] {
            if (!keep.isValid())
                return;
            m_view->setCurrentIndex(keep);
            m_view->edit(keep);
        });
    } else if (chosen == removeAct) {
        removeCurrent();
    }
}

void MainWindow::updateStatus()
{
    m_status->setText(QStringLiteral("共 %1 条，当前筛出 %2 条")
                          .arg(m_model->rowCount()).arg(m_proxy->rowCount()));
}

void MainWindow::dragEnterEvent(QDragEnterEvent *event)
{
    if (event->mimeData()->hasUrls())
        event->acceptProposedAction();
}

void MainWindow::dropEvent(QDropEvent *event)
{
    QStringList files;
    const QList<QUrl> urls = event->mimeData()->urls();
    for (const QUrl &url : urls) {
        if (!url.isLocalFile())
            continue;
        const QString f = url.toLocalFile();
        if (QFileInfo(f).isDir())
            files << imagesInDir(f);
        else
            files << f;
    }

    if (!files.isEmpty()) {
        addFiles(files);
        event->acceptProposedAction();
    }
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    saveSettings();
    saveCollection();
    QMainWindow::closeEvent(event);
}

int MainWindow::currentSourceRow() const
{
    const QModelIndex idx = m_view->currentIndex();
    if (!idx.isValid())
        return -1;
    return m_proxy->mapToSource(idx).row();
}

QString MainWindow::dataFile() const
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
        + QStringLiteral("/collection.json");
}

void MainWindow::saveCollection() const
{
    m_model->saveToFile(dataFile());
}

void MainWindow::loadSettings()
{
    QSettings s;
    restoreGeometry(s.value(QStringLiteral("window/geometry")).toByteArray());
    m_lastDir = s.value(QStringLiteral("lastDir")).toString();
    if (m_lastDir.isEmpty())
        m_lastDir = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
}

void MainWindow::saveSettings() const
{
    QSettings s;
    s.setValue(QStringLiteral("window/geometry"), saveGeometry());
    s.setValue(QStringLiteral("lastDir"), m_lastDir);
}
