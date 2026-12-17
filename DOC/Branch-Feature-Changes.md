# 分支功能变化说明

本文档整理本分支相对 `master` 的功能、入口、行为边界、实现位置和验证方式。版本编号和发布规则见[版本管理办法](Version-Management.md)，项目协作约定见 [AGENTS.md](../AGENTS.md)。

## 版本记录

| SR 版本 | 类型 | 内容 |
| --- | --- | --- |
| `SR v1.0.0` | 功能 | 新增流式智能解压与单 TAR 处理 |
| `SR v1.1.0` | 功能 | 新增可配置的右键菜单压缩格式 |
| `SR v1.2.0` | 功能 | Windows 安装器安全升级，使用 Restart Manager 或安全延迟替换完成文件更新 |

## 功能一：智能解压与单 TAR 流式处理

### 用户入口

- 命令行、GUI 和 SFX 支持 `-azsmart`。
- Explorer 右键菜单新增两个默认勾选的项目：
  - `智能解压`
  - `智能解压到桌面`
- File Manager 的菜单选项页可以开关上述两个菜单项。
- File Manager 打开根层只有一个 `.tar` 的压缩包时，直接显示 TAR 内部条目。

### 智能解压布局规则

智能解压根据压缩包元数据决定目标目录结构：

- 忽略空路径、反条目、已删除条目、辅助记录，以及支持情况下的备用流。
- 根层只有一个目录时，保留该目录直接解压，不再额外套一层压缩包同名目录。
- 根层只有一个文件时，直接解压到选定根目录。
- 根层有多个文件或目录时，创建压缩包同名目录后解压。
- 存在与压缩包同名的连续重复根目录时，按“排除重复根文件夹”语义忽略外层重复名称。
- 根层唯一负载是 `.tar` 时，展开 TAR 内容，并使用 TAR 文件名生成目标目录名。
- 目标目录已存在时，交互界面提供重命名、覆盖、取消三种选择；非交互模式默认自动生成唯一名称后重命名。
- 用户取消会终止解压，不会静默覆盖现有目录。
- 排除重复根目录后没有有效根条目时，弹出无文件提示并中止。
- 单个空目录也会被保留，不会误判为“没有文件”。

### 单 TAR 识别与打开

智能解压和 File Manager 共用同一个入口：

`NestedTar_OpenSingle(...)`

展开条件严格限定为：

- 外层压缩包根层恰好只有一个有效条目。
- 该条目是普通文件，不是目录。
- 条目本身以 `.tar` 结尾。
- TAR 位于子目录时不展开。
- 根层 TAR 旁边还有其他文件或目录时不展开。

已覆盖的嵌套格式包括 `.tar.7z`、`.tar.br`、`.tar.bz2`、`.tar.gz`、`.tar.liz`、`.tar.lz4`、`.tar.lz5`、`.tar.wim`、`.tar.xz`、`.tar.zip`、`.tar.zst`。

### 流式访问约束

TAR 不能落成本地临时文件，也不能把解压后的完整 TAR 缓存在内存中：

- 外层压缩包提供可 seek 流时，直接使用 `IInStream`。
- 只有顺序流时，向前读取继续沿用当前解压流。
- 需要向后 seek 时，释放当前流，并从句柄指向的外层压缩包起点重新启动解压。
- `Seek(END)` 通过扫描并丢弃固定大小的小缓冲区记录长度，不保留完整内容。
- 顺序 TAR 返回未知条目数量时，避免把 `UINT32_MAX` 直接交给代理层。

### 相关实现与测试

- 核心逻辑：`CPP/7zip/UI/Common/SmartExtract.cpp/.h`、`CPP/7zip/UI/Common/NestedTar.cpp/.h`
- 接入位置：`CPP/7zip/UI/Common/Extract.cpp`、`CPP/7zip/UI/Common/CompressCall.cpp`、`CPP/7zip/UI/Explorer/ContextMenu.cpp`、`CPP/7zip/UI/FileManager/MenuPage.cpp`、`CPP/7zip/UI/Console/Main.cpp`、`CPP/7zip/UI/GUI/ExtractGUI.cpp`
- 语言与构建：`CPP/7zip/UI/Explorer/SmartExtractRes.h`、`.github/workflows/patch-smart-extract-lang.ps1`、`.github/workflows/smart-extract-lang/`
- 回归测试：`tests/smart-extract.test`、`tests/test-smart-extract-lang.ps1`、`tests/manual-smoke.md`

## 功能二：可配置的右键菜单压缩格式

### 新增格式

右键菜单通过统一格式描述表 `CPP/7zip/UI/Explorer/CompressFormats.h` 管理以下格式：

| 格式 | 压缩包类型 | 扩展名 |
| --- | --- | --- |
| Brotli | `brotli` | `.br` |
| bzip2 | `bzip2` | `.bz2` |
| gzip | `gzip` | `.gz` |
| LZ4 | `lz4` | `.lz4` |
| LZ5 | `lz5` | `.lz5` |
| Lizard | `lizard` | `.liz` |
| TAR | `tar` | `.tar` |
| WIM | `wim` | `.wim` |
| XZ | `xz` | `.xz` |
| Zstandard | `zstd` | `.zst` |

### 菜单顺序

压缩菜单顺序固定为：

1. `添加到压缩包...`
2. `添加到 <压缩包>.7z`
3. `添加到 <压缩包>.zip`
4. 按格式描述表顺序显示全部可选格式
5. 三个邮件压缩项
6. Hash/CRC 项

邮件项移动到全部压缩格式之后、Hash/CRC 项之前，并与 File Manager 选项页中的顺序保持一致。

### 默认勾选状态

默认勾选：

- 智能解压、智能解压到桌面。
- 已有的测试、打开、Open As。
- 添加到压缩包、添加到 7z、添加到 zip。
- 添加到 `.zst`。
- 已有的 CRC 项。

默认不勾选：

- 解压到当前位置、解压到 `<文件夹>`。
- 所有邮件压缩项。
- 除 `.zst` 外的全部可选压缩格式。

默认值集中在 `ContextMenuFlags.h` 的 `kDefaultContextMenuItems` 中。

### 设置与压缩参数

- Explorer 和 File Manager 各自独立显示并保存菜单项开关状态。
- 通过右键菜单压缩时，复用对应格式已经保存的压缩参数，以及手动压缩使用的共享参数构建逻辑。
- `.tar` 和 `.wim` 支持多条目创建；单流压缩格式不静默套用多条目语义。
- 可见菜单文案由 `IDS_CONTEXT_COMPRESS_TO` 加 `{0}` 构成，通过语言文件本地化，不在 `.rc` 中写死中文。

### 相关实现与测试

- 标志与默认值：`CPP/7zip/UI/Explorer/ContextMenuFlags.h`
- 格式表：`CPP/7zip/UI/Explorer/CompressFormats.h`
- Explorer 命令与菜单：`CPP/7zip/UI/Explorer/ContextMenu.cpp`
- File Manager 选项页：`CPP/7zip/UI/FileManager/MenuPage.cpp`
- 注册表默认值与持久化：`CPP/7zip/UI/Common/ZipRegistry.cpp`
- 共享压缩调用：`CPP/7zip/UI/Common/CompressCall.cpp`
- 回归测试：`tests/context-menu-formats.test`、`tests/manual-smoke.md`

## 功能三：Windows 安装器安全升级

### 文件占用与 Restart Manager

- 通过动态加载 `Rstrtmgr.dll` 解析 Restart Manager 函数，不静态导入 Restart Manager API。
- 检测正在占用待替换文件的应用程序，并在提示中显示应用名称和仍有效的 PID。
- 弹窗前过滤已经退出的 PID。
- 每次点击“重试”都重新创建 Restart Manager session 并重新注册资源。
- 重试时重新计算应用是否可安全关闭/重启；用户明确选择手工重试后，保留手工重试模式。
- `OpenProcess` 因权限不足失败时，按进程仍存活处理。
- 占用处理逻辑拆分到 `C/Util/7zipInstall/7zipInstallRestart.c/.h`，主安装器只负责安装流程控制。

### 升级替换流程

- 能安全释放占用时，优先原地替换已安装文件。
- Shell 扩展被占用时优先重启 Explorer，避免要求重启电脑。
- 对可由 Restart Manager 重启的应用，提示未保存数据可能丢失，并让用户选择自动关闭/重启。
- 对无法自动重启的应用，列出名称和 PID，要求用户手动关闭后点击“重试”。
- 用户取消或仍无法替换时，通过 `MoveFileEx` 安排重启后替换，并告知用户无需重新安装。
- 无法安排重启后替换时报告真实错误，不假报成功。
- 更换安装目录时保留旧安装直到新安装成功，成功后清理旧目录；旧文件仍被占用时安排重启后删除。
- 支持升级时替换 `7-zip.dll` 等 Shell 扩展 DLL，并刷新 Explorer 注册，无需先卸载再安装。

### 相关实现与测试

- 安装器主流程：`C/Util/7zipInstall/7zipInstall.c`
- Restart Manager 与占用释放：`C/Util/7zipInstall/7zipInstallRestart.c/.h`
- 构建集成：`C/Util/7zipInstall/7zipInstall.dsp`、`C/Util/7zipInstall/makefile`
- 回归检查：`tests/check-installer-imports.ps1`
- 手工场景：`tests/manual-smoke.md`
