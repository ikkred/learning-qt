# 图片收藏馆（阶段 2 · 主推 1）

老师阶段 2 那张图上给了两个主推，我挑了「表情包 / 壁纸 / 电影收藏馆」。
理由挺实在的：十天后小组那个 PersonalFinanceSystem 要用的就是 Model/View + 表格 + 数据持久化，
这套东西最像，等于提前把功课做了。

## 怎么跑

```powershell
$env:PATH = "D:\Qt\6.12.1\mingw_64\bin;D:\Qt\Tools\mingw1510_64\bin;D:\Qt\Tools\Ninja;D:\Qt\Tools\CMake_64\bin;" + $env:PATH
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release `
      -DCMAKE_PREFIX_PATH="D:\Qt\6.12.1\mingw_64" `
      -DCMAKE_CXX_COMPILER="D:\Qt\Tools\mingw1510_64\bin\g++.exe"
cmake --build build
```

然后双击 `build\PicGallery.exe`。命令行直接启动要先把 Qt 的 bin 加进 PATH，不然缺 dll。

## 文件

```text
collectionmodel.h/.cpp   自己写的 QAbstractListModel（数据 + JSON 存读 + 缩略图缓存）
filterproxy.h/.cpp       QSortFilterProxyModel 子类，重写 filterAcceptsRow
itemdelegate.h/.cpp      QStyledItemDelegate 子类，自己画 + QSpinBox 编辑评分
previewdialog.h/.cpp     双击看大图
mainwindow.h/.cpp        工具栏、搜索框、图标视图、右键菜单、拖拽、QSettings
main.cpp                 设 org/app 名，不然 QSettings 和 AppData 会跑到别的名字下
```

## 做了哪些（对着图上清单）

V1 要求的都在：

- 自定义 `QAbstractListModel` 管 名称 / 路径 / 标签 / 评分 / 收藏时间
- `QListView` 图标模式显示缩略图
- 添加图片、添加目录（同一路径只加一次）
- JSON 保存数据，自动存到 `%APPDATA%\ikkred\PicGallery\collection.json`
- 双击看大图，右键菜单能改名、改标签、取消收藏

V2 的也基本做完了：

- `QSortFilterProxyModel` 按名字 / 标签 / 星级过滤
- 自定义 Delegate 画星星和标签小胶囊；评分用 `QSpinBox` 编辑，提交后写回 Model
- `QSettings` 记上次打开的目录和窗口大小
- 拖拽导入（文件和文件夹都行）
- 导出 / 导入 JSON

## 没做完的

- 异步 HTTP 拉随机图那条（主推 1 的 V2 最后一项），留给阶段 3 一起搞，网络那块光 `QNetworkReply` 生命周期就得写一阵
- 排序是 `QString` 直接比，中文按码位排，不是拼音顺序，看着有点乱，暂时没管
