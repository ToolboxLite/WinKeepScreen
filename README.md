# KeepScreen

纯 C 编写的 Windows 防休眠、防锁屏托盘工具。

## 功能

- 空闲超过设定时间（默认 5 分钟，可在托盘菜单调整）后微移鼠标 1–3 像素。
- 锁屏期间不做任何操作。
- 托盘菜单可以查看状态、暂停或恢复、开关开机自启动。
- 可以单独运行，也可以由 [WinToolboxLite](https://github.com/ToolboxLite/WinToolboxLite) 统一管理。

## 下载

在 [Releases](https://github.com/ToolboxLite/WinKeepScreen/releases) 下载 `KeepScreen.exe`，直接运行。

命令行参数：

| 参数 | 作用 |
| --- | --- |
| `--install` | 安装到 `%LOCALAPPDATA%\KeepScreen` 并开启开机自启动 |
| `--uninstall` | 停止运行，移除开机自启动并删除安装文件 |
| `--silent` | 配合 `--install` / `--uninstall`，不弹窗 |

## 构建

见 [ToolboxLite 统一构建文档](https://github.com/ToolboxLite/WinToolboxLite/blob/main/BUILD.md)。
