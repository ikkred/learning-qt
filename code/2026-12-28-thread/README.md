# ThreadLab（第四层练习：多线程 + CMake 分层）

对应讲义 40、41、42。一个「前台 / 后厨」最小实验：

- 前台（GUI 主线程）：两个按钮、一个进度条、一个日志框
- 后厨（工作线程）：`Worker`，`moveToThread` 搬进去，20 步慢慢磨，每步报一次进度
- 叫停：主线程直接调 `Worker::requestCancel()` 把 `std::atomic<bool>` 置位，Worker 循环里每步检查一次

## 分层

```text
CMakeLists.txt     根：find_package(Qt6 Core Widgets) + 两个子目录
core/              app_core 静态库，只链 Qt6::Core（不许出现 QWidget）
ui/                app_ui 可执行，链 app_core + Qt6::Widgets，单向依赖
```

## 编译运行

```powershell
$env:PATH = "D:\Qt\6.12.1\mingw_64\bin;D:\Qt\Tools\mingw1510_64\bin;D:\Qt\Tools\Ninja;D:\Qt\Tools\CMake_64\bin;" + $env:PATH
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release `
  -DCMAKE_PREFIX_PATH="D:\Qt\6.12.1\mingw_64" `
  -DCMAKE_CXX_COMPILER="D:\Qt\Tools\mingw1510_64\bin\g++.exe"
cmake --build build
# 直接双击 exe 的话先把 Qt 的 dll 部署到旁边
& "D:\Qt\6.12.1\mingw_64\bin\windeployqt.exe" --release --no-translations build\app_ui.exe
```

## 两个注意点（都是踩出来的）

1. 跨线程的信号，`connect` 一定要带接收方上下文对象，否则 lambda 会在发信号的线程里直接跑，一碰控件就崩。
2. 耗时槽里的取消靠原子变量 + 自己检查，靠信号槽通知没用（队列槽排在正在跑的任务后面，进不来）。
