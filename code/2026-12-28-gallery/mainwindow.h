#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QModelIndex>

class CollectionModel;
class FilterProxy;
class QLabel;
class QLineEdit;
class QListView;

// 主窗口：工具栏 + 搜索框 + 图标视图
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;
    void closeEvent(QCloseEvent *event) override;

private slots:
    void addImages();
    void addFolder();
    void removeCurrent();
    void importJson();
    void exportJson();
    void openPreview(const QModelIndex &proxyIndex);
    void showContextMenu(const QPoint &pos);
    void updateStatus();

private:
    void buildUi();
    void loadSettings();
    void saveSettings() const;
    void addFiles(const QStringList &files);
    void saveCollection() const;
    QString dataFile() const;
    int currentSourceRow() const;

    CollectionModel *m_model = nullptr;
    FilterProxy *m_proxy = nullptr;
    QListView *m_view = nullptr;
    QLineEdit *m_search = nullptr;
    QLabel *m_status = nullptr;
    QString m_lastDir; // 上次打开图的目录，QSettings 里记着
};

#endif // MAINWINDOW_H
