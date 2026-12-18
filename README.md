# Self Compression Executable


SCX 是一个 Windows 命令行工具：把一份文本清单中列出的文件和目录打包成一个**自压缩 exe**。该 **自压缩 exe**运行后会在当前目录生成指定的 zip 压缩包。
> 不是这个命令行工具哦~

- 输入清单支持多个文件、多个目录递归收集，并可为每个条目指定 zip 内的目标名称。
- 一次可传入多个输入清单，每个清单各自生成一个自解压 exe，并各自显示一条进度条。
- 生成阶段通过 `libtcc` 将内嵌的 `miniz` + 打包程序直接编译为可执行文件，不调用外部 `tcc.exe`。

## 工作流程

```
输入 txt 清单
   │  解析 target 行与 "源路径|压缩包内名称" 映射
   ▼
collectFiles()
   │  递归收集文件，生成 (磁盘源路径, zip 内目标路径)
   ▼
buildZipExecutable()
   │  生成 ZipCompress.c / miniz.c / miniz.h
   │  通过 libtcc (libtcc.dll) 编译为 <target 去扩展名>.exe
   ▼
运行生成的 exe
   └─ 调用 miniz 写出 target 指定的 zip 文件
```

## 输入清单格式

清单为 UTF-8 文本，每行一条记录。

1. 首行（可选）指定输出压缩包名称：

   ```
   target:g.zip
   ```

   未指定时默认为 `ZIP.zip`；生成的 exe 名为压缩包去扩展名加 `.exe`，例如 `g.zip` → `g.exe`。

2. 后续行为映射，格式为 `源路径|压缩包内名称`：

   - `源路径` 是文件时，`压缩包内名称` 作为该文件在 zip 中的路径/文件名。
   - `源路径` 是目录时，`压缩包内名称` 作为 zip 内的根目录名，目录下的文件保持相对目录结构。
   - `源路径` 可为相对路径或绝对路径；`压缩包内名称` 统一转换为 `/` 分隔。
   - `压缩包内名称` 为空时回退为源文件名（目录取目录名）。

示例清单：

```text
target:g.zip
.gitmodules|.gitmodules
utfcpp|utfcpp
SCX.vcxproj.user|g.user
utfcpp\API_REFERENCE.md|API_REFERENCE.md
utfcpp\README.md|readme.md
test.txt|docs/test.txt
```

以上会生成 `g.exe`；运行 `g.exe` 后得到 `g.zip`，其中：

- `.gitmodules` → `.gitmodules`
- `utfcpp` 目录 → `utfcpp/...`（保持递归目录结构）
- `SCX.vcxproj.user` → `g.user`
- `utfcpp\API_REFERENCE.md` → 根目录下的 `API_REFERENCE.md`
- `utfcpp\README.md` → 根目录下的 `readme.md`
- `test.txt` → `docs/test.txt`

## 用法

```text
SCX.exe <txt文件> [txt文件...]
```

使用`scx-generator.html`可以可视化生成该文件(仅 `Chrome` / `Edge` 等浏览器)。

示例：

```text
SCX.exe test.txt
SCX.exe a.txt b.txt
```

行为说明：

- 每个输入 txt 都会生成对应的自解压 exe，过程为：解析清单 → 收集文件 → 生成中间 C 文件 → 用 libtcc 编译。
- 每个输入 txt 在控制台显示一条独立进度条（前缀为清单文件名，后缀为当前处理的路径）。
- 编译成功后会自动删除中间文件 `ZipCompress.c`、`miniz.c`、`miniz.h`；失败时保留以便排查，并输出 libtcc 的错误信息。
- 生成的自解压 exe 在哪个目录运行，就会在该目录写出 zip 文件。

## 项目结构

| 路径 | 说明 |
| --- | --- |
| `SCX.cpp` | 程序入口：解析参数、读取清单、管理进度条、调度收集与编译 |
| `parse.h` / `parse.cpp` | UTF-16/宽字符清单解析：`target` 行与 `源|目标` 映射 |
| `collect.h` / `collect.cpp` | 文件/目录递归收集与映射应用，输出 `(源路径, zip 内路径)` 列表 |
| `zipgen.h` / `zipgen.cpp` | 生成 C 源码、定位 tcc 运行时目录、调用 libtcc 编译 exe |
| `utils.h` / `utils.cpp` | UTF-8/宽字符转换、UTF-8 安全截断、字符串转义与拼接 |
| `minizfiles.h` | 内嵌的 miniz 头文件/源码与默认打包程序模板 |
| `libtcc/libtcc.h`、`libtcc.lib`、`libtcc.dll` | libtcc 头文件、导入库与运行时 DLL |
| `include/`、`lib/` | tcc 运行时所需系统头文件与库（crt、libtcc1 等） |
| `indicators/` | 进度条库（Git 子模块） |
| `utfcpp/` | UTF-8 处理库（Git 子模块） |
| `test.txt` | 示例输入清单 |
| `AnyTextToC/` | 文本转C字符串 |

## 构建

环境要求：

- Windows 10/11 x64
- Visual Studio（工程工具集 `v145`，语言标准 C++23，启用 `/utf-8`）
- Git 子模块：`indicators`、`utfcpp`

获取源码：

```bash
git clone --recursive <repo>
# 已有仓库时
git submodule update --init --recursive
```

使用 Visual Studio 打开 `SCX.slnx`，选择 `x64` 配置构建即可（链接器依赖已配置 `libtcc.lib`）。

## 运行依赖

- `libtcc.dll` 必须能被 `SCX.exe` 加载（与 `SCX.exe` 同目录，或位于 `PATH`）。
- tcc 运行时目录（包含 `include/` 和 `lib/`）按以下顺序查找：
  1. 已加载的 `libtcc.dll` 所在目录
  2. 当前工作目录
  3. `SCX.exe` 所在目录及其向上最多 3 级父目录
- 典型布局为将 `SCX.exe` 放在仓库根目录（与 `libtcc.dll`、`include/`、`lib/` 同级），或在开发时保证上述路径可被解析。

## 生成的自压缩 exe

- 由 tcc 编译，x64 Windows 控制台程序。
- 内嵌源文件路径与 zip 目标路径表，运行时逐个调用 `mz_zip_writer_add_file` 写入压缩包。
- 输出文件名来自清单首行 `target:` 的值，未配置时为 `ZIP.zip`。

## 许可证

本项目自身代码采用 [The Unlicense](LICENSE)（公有领域 / 公共领域贡献），可自由复制、修改、分发、商用，无需署名。

项目内含的第三方组件（`indicators`、`utfcpp`、`miniz`、TinyCC / `libtcc` 等）仍遵循各自目录中的许可证，不因本项目采用 The Unlicense 而变更。

## 注意事项

- 清单必须为合法 UTF-8 编码。
- 源路径不存在或不可访问时会被跳过。
- zip 内路径为 UTF-8；待打包源文件路径建议保持 ASCII/ANSI，避免在非 UTF-8 系统代码页下因 tcc 使用标准 `fopen` 而无法打开中文路径。
- 生成的 exe 依赖当前工作目录读写源文件与 zip 包，请确保运行时的源文件路径与清单中一致。
