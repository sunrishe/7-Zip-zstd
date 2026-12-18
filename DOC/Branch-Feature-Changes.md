# 分支功能变化说明

本文档整理本分支相对 `master` 的功能、入口、行为边界、实现位置和验证方式。版本编号和发布规则见[版本管理办法](Version-Management.md)，项目协作约定见 [AGENTS.md](../AGENTS.md)。

## 版本记录

| SR 版本 | 类型 | 内容 |
| --- | --- | --- |
| `SR v1.0.0` | 功能 | 新增流式智能解压与单 TAR 处理 |
| `SR v1.1.0` | 功能 | 新增可配置的右键菜单压缩格式 |
| `SR v1.2.0` | 功能 | Windows 安装器安全升级，使用 Restart Manager 或安全延迟替换完成文件更新 |
| `SR v1.3.0` | 功能 | 统一各新增压缩格式的默认为“标准”等级 |
| `SR v1.4.0` | 功能 | File Manager 支持按 Esc 关闭主窗口 |
| `SR v1.5.0` | 功能 | 归档目标名避让重名并保留单 TAR 源文件的名称 |
| `SR v1.6.0` | 功能 | 统一右键菜单、对话框、SFX、Hash、File Manager 和 Far 的归档命名规则 |
| `SR v1.7.0` | 功能 | “添加到压缩包”支持文件列表、添加、删除和拖放 |
| `SR v1.8.0` | 功能 | 单流格式对多个条目或目录自动创建 TAR 后压缩 |
| `SR v1.8.1` | 修复 | 补全 File Manager 设置页、颜色模式及压缩器界面漏译，并为 Windows 安装器增加简体、繁体中文界面 |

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
- `.tar` 和 `.wim` 支持多条目创建；可创建的单流格式按下文“功能七：单流格式自动 TAR 封装”的规则处理单个文件和多个条目。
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
- 界面语言与资源加载：`C/Util/7zipInstall/7zipInstallLang.c/.h`；安装器把同一组 `en.ttt`、`zh-cn.txt`、`zh-tw.txt` 翻译片段以 `RCDATA` 内嵌，启动时按 Windows 用户界面语言选择简体中文或繁体中文，其余语言回退英文。安装器标题、按钮、升级与文件占用提示、错误和状态文字均走该语言表。
- 构建集成：`C/Util/7zipInstall/7zipInstall.dsp`、`C/Util/7zipInstall/makefile`
- 回归检查：`tests/check-installer-imports.ps1`
- 手工场景：`tests/manual-smoke.md`

## 功能四：File Manager 按 Esc 关闭窗口

- File Manager 主窗口的加速键新增 `VK_ESCAPE` 到 `IDM_CLOSE_BY_ESC` 的映射。
- 普通状态下按 `Esc` 会发送 `WM_CLOSE`，继续执行原有的状态保存、拖放注销、窗口信息保存和退出流程。
- 当焦点位于路径编辑框、组合框，或文件列表的内联重命名编辑框时，主消息循环不会先把 `Esc` 翻译为关闭命令，而是交给当前编辑控件取消编辑。
- 模态对话框和消息框使用各自的消息循环，仍然优先处理 `Esc`，不会触发主窗口关闭。

相关实现：

- 加速键表：`CPP/7zip/UI/FileManager/resource.rc`
- 消息循环与编辑态判断：`CPP/7zip/UI/FileManager/FM.cpp`
- `Esc` 关闭命令处理：`CPP/7zip/UI/FileManager/MyLoadMenu.cpp`
- 主窗口关闭流程：`CPP/7zip/UI/FileManager/FM.cpp`
- 手工验证：`tests/manual-smoke.md`

## 功能五：归档名统一生成与目标避让

- 归档基础名由源选择和输出类别统一确定：单个 `.tar` 源文件保留 `.tar`；其他单扩展文件去掉源扩展名；多扩展名、目录和多选保持既有规则。Hash 输出仍以完整源文件名作为基础名。
- 最终名称统一追加当前目标扩展名，并检查目标目录中是否已有同名文件；已存在时依次尝试 `_2`、`_3`。基础名以 `.tar` 结尾时，编号插在 `.tar` 之前，例如 `update_projects_2.tar.7z`。
- Explorer 右键直接格式菜单、Hash 生成、Add to Archive 初始名与格式切换、SFX 切换、File Manager 新建归档以及 Far 插件共用同一套基础名和最终名称避让函数；切换格式不会沿用上一个目标格式产生的编号。
- 单流格式不再在对话框中改用原始文件名作为归档基础名，右键菜单与对话框得到的名称保持一致。
- 手动修改归档名后切换格式时保留手改基础名并替换上一个目标扩展名；手动确认已存在的归档名时仍按 Update mode 的显式更新流程处理。

相关实现：

- 唯一名称检查：`CPP/7zip/UI/Common/ArchiveName.cpp/.h`
- Explorer 右键名称：`CPP/7zip/UI/Explorer/ContextMenu.cpp`
- 对话框名称：`CPP/7zip/UI/GUI/CompressDialog.cpp`
- 单文件格式能力与对话框入口：`CPP/7zip/UI/GUI/UpdateGUI.cpp`
- Far 插件名称与构建对象：`CPP/7zip/UI/Far/PluginWrite.cpp`、`CPP/7zip/UI/Far/makefile`
- 7zG 构建对象：`CPP/7zip/UI/GUI/makefile`

## 功能六：添加到压缩包文件列表

- “添加到压缩包”对话框顶部新增文件列表，显示名称、大小和所在文件夹。
- 列表最初显示右键菜单或命令行传入的条目；可以继续从不同目录添加文件。
- `添加...` 支持一次多选文件并追加到列表，可重复使用。
- `删除` 移除列表中选中的条目。
- 对话框窗口接受资源管理器拖放，拖入的文件或文件夹会自动识别并追加到列表。
- 确认后，列表中的所有条目按当前路径模式写入同一个压缩包。
- 空列表不能开始压缩；单流压缩格式在列表只有一个普通文件时保持原始单流，列表包含目录或多个条目时自动套 TAR 并使用短 tar 扩展名（如 `.tzst`）。
- 对话框内容超过当前显示器工作区时，窗口高度限制在工作区内并显示纵向滚动条；可通过滚动条和鼠标滚轮访问底部控件。屏幕空间足够时不显示滚动条。

相关实现：

- 文件列表、添加/删除和拖放：`CPP/7zip/UI/GUI/CompressDialog.cpp`
- 输入路径传递：`CPP/7zip/UI/GUI/UpdateGUI.cpp`
- 对话框资源与语言 ID：`CPP/7zip/UI/GUI/CompressDialog.rc`、`CompressDialogRes.h`
- 手工验证：`tests/manual-smoke.md`

## 功能七：单流格式自动 TAR 封装

单流格式不再要求只能有一个条目。需要写入多个条目时，先创建 TAR，再交给外层单流压缩器压缩。只处理新建归档；已有归档的追加或更新不在本功能范围内。

### 判定规则

- 恰好一个普通文件，且目标名没有显式要求 TAR：保持原始单流格式，例如 `payload.txt` → `payload.zst`。
- 恰好一个 `.tar` 普通文件：直接压缩这个 TAR，不再套第二层 TAR；例如 `payload.tar` → `payload.tar.zst`。
- 多个条目、单个目录（包括空目录），或目标名显式使用短 TAR 扩展名：先 TAR 后压缩。目标名显式带 TAR 扩展名时，单个普通文件也会封装进 TAR。
- 只影响下面的 8 个可创建单流格式。`7z`、`zip`、`wim`、`tar` 的行为不变。
- 自动选择的目标扩展名使用短别名；用户显式给出的长别名（如 `.tar.zst`）保持原样。

| 格式 | 普通扩展名 | TAR 扩展名 |
| --- | --- | --- |
| Brotli | `.br` | `.tbr` |
| bzip2 | `.bz2` | `.tbz2` |
| gzip | `.gz` | `.tgz` |
| LZ4 | `.lz4` | `.tlz4` |
| LZ5 | `.lz5` | `.tlz5` |
| Lizard | `.liz` | `.tliz` |
| XZ | `.xz` | `.txz` |
| Zstandard | `.zst` | `.tzst` |

### 入口与命名

- 命令行：多文件或目录输入时自动把原目标扩展名换成短 TAR 别名，例如 `7z a out.zst a.txt b.txt` 和 `7z a out.zst dirA` 都创建 `out.tzst`；单个普通文件仍创建 `out.zst`。通配符按最终匹配条目数决定是否套 TAR。显式指定单流格式（如 `-tzstd`）时，没有已知扩展名的目标在只有一个普通文件时追加 `.zst`，多条目或目录时追加短 TAR 别名。自动改名后的目标已经存在时不会覆盖。
- “添加到压缩包”对话框始终显示所有可创建的格式，不再因为初始选择多个条目就隐藏单流格式。文件列表为单个普通文件时选原始扩展名，增加文件、拖入目录或删除回单个文件时，自动更新目标扩展名和避让编号。
- Explorer 右键直接格式菜单在单个普通文件时显示原扩展名（如 `Add to .zst`），选择多个文件或目录时显示短 TAR 扩展名（如 `Add to .tzst`）。`CompressFormats.h` 的格式描述表统一维护两种扩展名。
- `.tbr` 的 TAR 内层映射与 `.tgz`、`.tzst` 等一致，智能解压可以展开自动生成的 `.tbr`。

### 实现

- 公共判定与命名逻辑位于 `CPP/7zip/UI/Common/Update.cpp`，使用格式的 `Flags_KeepName` 和主扩展名生成短 TAR 扩展名。
- 新增的是流式管线：TAR 输出通过 `CStreamBinder` 直接交给外层压缩器，不创建临时 TAR 文件，也不把完整 TAR 缓存在内存中。TAR 内部文件名固定为移除目标扩展名后的 `.tar` 名，便于智能解压识别。
- 只有新建归档进入自动 TAR 管线；已有归档更新仍按原行为处理。
- 对话框的格式过滤、动态扩展名和文件列表刷新位于 `CPP/7zip/UI/GUI/UpdateGUI.cpp`、`CompressDialog.cpp/.h`。
- 回归测试：`tests/auto-tar.test`、`tests/context-menu-formats.test`、`tests/manual-smoke.md`。

## 默认压缩参数与默认等级

下表适用于命令行直接创建、右键菜单直接创建，以及没有保存过格式参数的情况。默认值来自各格式 handler/codec 的初始值。

| 格式 | 默认方法 | 默认等级 | 默认线程 | 其他默认值 |
| --- | --- | --- | --- | --- |
| `7z` | LZMA2 | 5 | 自动（按 CPU） | 字典 32 MiB，默认 solid；等级 0 使用 Copy |
| `zip` | Deflate | 5 | 自动（按 CPU、文件数和内存限制） | 等级 0 使用 Store，失败时可回退 Store |
| `gz` | Deflate | 7 | 单线程 | 等级低于 7 时写 Fastest 标志 |
| `bz2` | BZip2 | 5 | 自动（按 CPU） | 块大小约 900 KiB，1 pass |
| `xz` | LZMA2 | 5 | 自动（按 CPU） | 字典 32 MiB，校验 CRC32 |
| `zst` | Zstd | 11 | 自动（按 CPU） | 写入字典 ID 和 checksum 标志 |
| `br` | Brotli | 6 | 单线程 | 原始 `.br` 使用单线程 |
| `lz4` | LZ4 | 6 | 1 线程 | 等级范围 1..12 |
| `lz5` | LZ5 | 7 | 自动（按 CPU） | 等级范围 1..15 |
| `liz` | Lizard | 15 | 自动（按 CPU） | 15 是 M1/FastLZ4 的标准等级 |
| `tar` | 不压缩 | 不适用 | 不适用 | 默认 GNU tar 风格 |
| `wim` | 不压缩 | 不适用 | 不适用 | 头部和资源均未压缩 |

默认等级对应“添加到压缩包”对话框中各格式压缩等级的“标准”项：

- 7z、zip、bzip2、xz 的标准等级是 5；gzip 的标准等级是 7。
- Zstandard 的标准等级是 11，Brotli 是 6，LZ4 是 6，LZ5 是 7，Lizard M1 是 15。
- Lizard M2/M3/M4 的标准等级分别是 25/35/45。
- 新增格式的原默认等级（Zstd、Brotli、LZ4、LZ5 为 3，Lizard 为 10）已调整为上述标准等级。

用户保存过格式压缩参数时，这些参数优先于默认等级：

- “添加到压缩包”对话框从注册表读取该格式的参数；存在已保存等级时继续使用，没有时才选中当前格式/方法的“标准”等级。
- 右键菜单复用该格式已保存的压缩参数；没有保存项时使用上表的 handler/codec 默认值。
- `CompressFormats.h` 只定义菜单标志、格式类型和扩展名，不保存压缩等级等参数。

相关实现：

- 对话框默认等级选择：`CPP/7zip/UI/GUI/CompressDialog.cpp`
- 右键菜单参数转发：`CPP/7zip/UI/Common/CompressCall.cpp`
- GZip 默认等级：`CPP/7zip/Archive/GzHandler.cpp`
- codec 默认等级：`CPP/7zip/Compress/ZstdEncoder.h`、`BrotliEncoder.h`、`Lz4Encoder.h`、`Lz5Encoder.h`、`LizardEncoder.h`
- 命令行默认等级回归：`tests/default-levels.test`

## 界面翻译补全

- “选项 → 设置”页原先缺少 `2509`–`2513` 的中文翻译，界面显示 `Want ArcHistory`、`Want PathHistory`、`Want CopyHistory`、`Want FolderHistory`、`Use Lowercase Hashes`。
- 同一类漏译还包括设置页的 `Color Mode:` 标签（`3104`）及其 `classic` / `dark` / `system` / `INI used` / `Old OS` 选项、提取对话框的“Open target folder”（`104`）、zstd 超快级别与高级最大级别名称、CRC 数据流及名称校验，以及 `PropertyName.rc` 中未进入英文模板的属性名。上述条目已补全，纯技术缩写（`CRC`、`SHA-1`、`SHA-256`、`WSL`）保持原写法并补齐键。
- 英文模板 `en.ttt` 与简繁中文片段（`zh-cn.txt`、`zh-tw.txt`）各只有一个片段文件。语言补丁脚本读取全部条目并按资源 ID 排序，覆盖已有译文，再把新增条目插到官方语言文件中保持 ID 递增的对应位置。新增或调整 Fork 翻译（包括安装器文案）时必须同步更新这三个片段；主程序用它们修补 `Lang` 文件，安装器编译时把它们嵌入 `RCDATA`。源码、`.rc` 和安装包生成逻辑不写死中文。
- Hash/CRC 菜单标题及其技术缩写保持原样。
- 回归测试：`tests/test-smart-extract-lang.ps1`。

## 上游同步与版本

本分支在功能开发期间合并了 `master` 的上游更新：

- 同步 Zstandard 1.6.0。
- 同步 lizard 2.2。
- 上游同步不改变本分支的现有功能入口。前两段 7-Zip 基线版本或 ZS 标识可随上游 7-Zip-zstd 更新；SR 是独立管理的本分支版本，不随上游重置，规则见[版本管理办法](Version-Management.md)。

## 发布说明

版本来源、四段 Windows 文件版本的编码、递增规则、发布包命名和发布前检查统一记录在[版本管理办法](Version-Management.md)。改版本或改描述时不要在本文件另行写一份规则。
