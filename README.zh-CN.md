# BloodCodeGraph

[English](README.md) | **简体中文**

用 Blood 实现的本地代码图谱，提供库、命令行和 MCP stdio 服务。索引写入项目的 `.bloodcodegraph/bloodcodegraph.db`，与 RustCodeGraph 分开。内置轻量解析器可索引 `.blood` 文件中的声明和调用，无需安装 Blood 编译器。当前不迁移旧库。

## 安装本机制品

从 [GitHub Releases](https://github.com/hunzhiwange/bloodcodegraph/releases) 下载对应平台压缩包和同名 `.sha256` 文件，用 `shasum -a 256 -c <压缩包名>.sha256` 校验后解压到空目录。也可用 `npm install -g bloodcodegraph`。npm 首版 0.1.0 仅支持 macOS 15+ 的 Apple Silicon。

从源码构建后，在仓库根执行下列命令。已有制品时直接从包含 bin 和 licenses 的目录复制。选择全新的专用前缀，保留随附文档。无需管理员权限、Rust、Node、Blood 或系统 sqlite3。

```sh
(
  set -eu
  prefix="$HOME/.local/bloodcodegraph"
  mkdir -p "$HOME/.local"
  mkdir "$prefix"
  cp -R target/dist/. "$prefix/"
  "$prefix/bin/bloodcodegraph" --version
)
export PATH="$HOME/.local/bloodcodegraph/bin:$PATH"
```

## 索引与查询

```sh
project=$(mktemp -d)
printf '%s\n' 'def delivery_probe(): return 42' > "$project/main.py"
bloodcodegraph init -i -q "$project"
bloodcodegraph query delivery_probe -j -p "$project"
bloodcodegraph sync "$project"
```

运行账户需要能读取源码并写入项目索引目录。索引可能含源码片段，请限制访问并排除版本控制。只向可信客户端开放需要的项目。默认监听模式可启动共享进程，使用本地套接字或 Windows 回环端口。

## MCP

在客户端的 stdio 配置中把 command 设为安装后的程序绝对路径，args 设为下例参数，并替换项目路径。直连模式不需要后台监听，标准输入输出用于逐行 JSON-RPC。

```sh
bloodcodegraph serve --mcp --no-watch -p "$project"
```

初始化后调用 `bloodcodegraph_search`，参数为 `{"query":"delivery_probe"}`。可用 `BLOODCODEGRAPH_MCP_TOOLS=search,node` 限定工具。CLI 的 install 和 uninstall 管理 Codex、Cursor、opencode 配置，会写入用户或项目设置。手工配置时无需运行这两个命令。

## 卸载

先停止客户端及相关服务，移除自己添加的 MCP 条目和 PATH 设置。若需要删除示例索引，核对项目路径后执行 `bloodcodegraph uninit -f -p "$project"`。卸载程序时删除上面创建的专用目录，或用 `npm uninstall -g bloodcodegraph` 卸载 npm 版本。其他项目的索引独立保留。

## 从源码离线构建

以下路径相对源码根。准备 Blood 0.0.23 和随附 std-store、Clang 16+、系统开发头、cc、ar、tar。将 BLOOD 设为编译器绝对路径。准备阶段需要读取依赖、写入工作区和临时目录，并执行本机探测程序。

1. 按 [Blood 包恢复](docs/dependencies.md) 将锁定 tar 放入 target，执行其中的“空缓存自举”。缺少 pkg 时直接运行工作区命令会装载失败。
2. 将 [SQLite 归档](docs/sqlite.md) libsqlite3-sys-0.35.0.crate 放入 target。缺省位置没有文件时会尝试联网，离线时可显式指定 BLOODCODEGRAPH_SQLITE_ARCHIVE。
3. 联网时运行 `git -c core.autocrlf=false submodule update --init`，检出 `vendor/` 下的 8 个语法仓库。准备 Node.js 18+ 和 Tree-sitter CLI 0.25.10，按[语法输入](docs/grammars.md)准备注册表包及 Nix 源码。默认从本仓库子模块生成语法，无需 RustCodeGraph。已有校验过的预生成缓存时，可按[原生构建](docs/native-build.md)指定缓存路径。

```sh
(
  set -eu
  export BLOOD_NO_VERDICT_CACHE=1
  if [ "$(uname -s)" = Darwin ]; then export MACOSX_DEPLOYMENT_TARGET=15.0; fi
  "$BLOOD" run bcgprep.main -- packages
  "$BLOOD" run bcgprep.main -- sqlite
  "$BLOOD" run bcgprep.main -- grammars
  "$BLOOD" check src tools
  "$BLOOD" lint src tools
  "$BLOOD" build --release bloodcodegraph.main -o target/bloodcodegraph
  target/bloodcodegraph --version
  "$BLOOD" run bcgprep.main -- dist
  "$BLOOD" test --engine native tools/distribution_tests.blood
  "$BLOOD" test --engine native src/daemon/transport_tests.blood
)
```

dist 只打包本机可执行文件、文档和许可证，拒绝覆盖 target/dist。重复构建前移走旧制品。缺少 target/grammar-notices.txt 时重新执行 grammars。版本见 src/main.blood。许可缺项见 [第三方声明](THIRD-PARTY-NOTICES.md)。

## 平台范围

| 平台 | 本地验证范围 |
| --- | --- |
| macOS arm64 | 原生构建、Unix 长路径回退及端点清理 |
| Linux | 尚无本次原生运行记录 |
| Windows | 尚未实测。Blood 支持为实验状态，SQLite 探测与目录交换仍有限制。程序名使用 bloodcodegraph.exe，端口占用需在 Windows 验证 |

## CI 与发布

推送到 `main` 或提交 PR 时，GitHub 托管运行器会从源码构建原生包。在 **Actions → Release → Run workflow** 手动试跑只构建，不发布。下载 `release` 制品可取得 Linux x64/arm64、macOS arm64 压缩包、npm 包及 `SHA256SUMS`。Windows x64 为实验性构建，仅成功时附带 ZIP。差分范围见 [对照记录](docs/parity.md)。

推送与 `src/main.blood` 中 `VERSION` 一致的新标签 `vX.Y.Z` 会创建 GitHub Release。若需同步发布 npm，在 npm 包设置中添加 GitHub Actions 可信发布者，指定仓库 `hunzhiwange/bloodcodegraph`、工作流 `release.yml`，再设置 Actions 仓库变量 `PUBLISH_NPM=true`。已发布的 npm 0.1.0 会跳过。
