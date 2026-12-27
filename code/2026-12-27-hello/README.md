# HelloQt —— 第一个 Qt 6 窗口

## 功能

一个 360×200 的小窗口，中间一行文字、下面一个按钮。点按钮数字加一，用来验证「工程能编译、能运行、信号槽能通」。

## 涉及的知识点

| 知识点 | 在这个工程里的体现 |
| --- | --- |
| `QApplication` / `exec()` | `main.cpp` 里创建应用对象并进入事件循环 |
| `QWidget` 子类 + `Q_OBJECT` | `widget.h` 声明 `Widget : public QWidget`，moc 为它生成元对象代码 |
| 对象树 | `new QLabel(..., this)`、`new QPushButton(..., this)` 挂到 `this` 下，自动释放 |
| 布局管理器 | `QVBoxLayout` 垂直排布，不使用绝对坐标 |
| 信号与槽 | `connect(button, &QPushButton::clicked, this, &Widget::onButtonClicked)` 函数指针语法 |

## 构建与运行

### 方式一：Qt Creator（推荐）

1. **文件 → 打开文件或项目**，选中本目录的 `CMakeLists.txt`
2. 选 Kit：`Desktop Qt 6.12.1 MinGW 64-bit`
3. 点左下角 ▶ 运行

### 方式二：命令行

```powershell
$env:PATH = "D:\Qt\6.12.1\mingw_64\bin;D:\Qt\Tools\mingw1510_64\bin;D:\Qt\Tools\Ninja;" + $env:PATH
cd D:\qt-learning\code\2026-12-27-hello

# 配置
D:\Qt\Tools\CMake_64\bin\cmake.exe -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release `
  -DCMAKE_PREFIX_PATH="D:\Qt\6.12.1\mingw_64" `
  -DCMAKE_CXX_COMPILER="D:\Qt\Tools\mingw1510_64\bin\g++.exe"

# 编译
D:\Qt\Tools\CMake_64\bin\cmake.exe --build build

# 运行
.\build\HelloQt.exe
```

> 直接双击 `HelloQt.exe` 可能提示缺少 `Qt6Widgets.dll`，因为 DLL 不在系统 PATH 里。用上面的命令行（已把 Qt 的 bin 加进 PATH），或者用 Qt Creator 运行即可。

## 环境

- Qt 6.12.1（mingw_64）
- CMake 3.30.5
- MinGW g++ 15.1.0
- Ninja
