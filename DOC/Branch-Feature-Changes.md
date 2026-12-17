# 分支功能变化说明

本文档整理本分支相对 `master` 的功能、入口、行为边界、实现位置和验证方式。版本编号和发布规则见[版本管理办法](Version-Management.md)，项目协作约定见 [AGENTS.md](../AGENTS.md)。

## 版本记录

| SR 版本 | 类型 | 内容 |
| --- | --- | --- |
| `SR v1.0.0` | 功能 | 新增流式智能解压与单 TAR 处理 |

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
