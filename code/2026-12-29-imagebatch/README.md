# ImageBatch（阶段 3：多线程图片批量压缩 + 水印）

对应讲义 40、41、42。老师阶段 3 主推第 1 个方向的最小版本 + 一点 V2。

## 功能

- 选图片 / 选文件夹（扫描 jpg、jpeg、png、bmp、webp）
- 后台线程逐张处理：按最长边缩放（只缩不放）→ 可加水印文字（右下角）→ 存成 jpg（质量可调）
- 主线程实时刷：进度条、缩略图墙、日志（每张一行，写清原尺寸、原体积、新体积）
- 取消：按「一张」为单位，点取消后当前这张做完就停
- 重名不覆盖：输出目录里已有同名文件就加 `_1`、`_2`
- 收尾统计：成功 / 失败张数，总体积前后对比

## 分层

```text
CMakeLists.txt     根：find_package(Qt6 Core Gui Widgets) + 两个子目录
core/              app_core 静态库：jobs.h（参数/结果结构体）、processor.h/.cpp（处理 + 取消）
ui/                app_ui 可执行：main.cpp（窗口、缩略图墙、进度、日志）
```

**关于「核心只链 Qt::Core」**：老师那页写的是 `app_core (STATIC, 仅 Qt::Core)`，但图片处理离不开 `QImage` / `QPainter`，它们在 `Qt6::Gui` 里。所以这里 `app_core` 链的是 `Qt6::Gui`。
真正守住的那条线是 **不依赖 Widgets**：core 里没有任何 `QWidget`，可以脱离界面单独编译、单独跑测试（把 ui 目录整个删掉，`app_core` 依然能编出来）。

## 编译运行

```powershell
$env:PATH = "D:\Qt\6.12.1\mingw_64\bin;D:\Qt\Tools\mingw1510_64\bin;D:\Qt\Tools\Ninja;D:\Qt\Tools\CMake_64\bin;" + $env:PATH
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release `
  -DCMAKE_PREFIX_PATH="D:\Qt\6.12.1\mingw_64" `
  -DCMAKE_CXX_COMPILER="D:\Qt\Tools\mingw1510_64\bin\g++.exe"
cmake --build build
& "D:\Qt\6.12.1\mingw_64\bin\windeployqt.exe" --release --no-translations build\app_ui.exe
```

## 实测（12 张 2600×1800 的样图）

| | 处理前 | 处理后 |
| --- | --- | --- |
| 单张尺寸 | 2600×1107 以上原尺寸 | 1600×1107 |
| 单张体积 | 122~146 KB | 50~57 KB |
| 整批体积 | 1.5 MB | 0.6 MB |

48 张那批跑到第 37 张点取消，进度条停在 77%，收尾写「停了 成功 37 失败 0」，没有卡住也没有崩。

## 还没做（V2 待办）

- `QtConcurrent::run` + `QFutureWatcher` 并行算缩略图，跟单 Worker 串行对比耗时
- 缩略图墙换成 `QAbstractListModel` + `QStyledItemDelegate`（现在是 `QListWidget` 偷懒版）
- 失败的图单独列一张表、支持跳过已存在的输出文件
- 按文件名自然排序（`QCollator` numeric）
