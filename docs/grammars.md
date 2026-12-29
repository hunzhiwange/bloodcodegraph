# Tree-sitter 原生输入

语法移植自 RustCodeGraph 2.9.13 的 `d27ec27940225d253312b2c6df5116aa622c4e27`，构建和测试无需检出该仓库。准备函数位于 `tools/grammars.blood`，从仓库根调用。它们返回空字符串表示成功，失败返回路径或诊断。
Blood 使用 [blood-tree-sitter v0.1.1](https://github.com/hunzhiwange/blood-tree-sitter/tree/v0.1.1)，子模块固定到 `4f6b4503a19ea8a669be3b693d147652bb898893`。直接编译该版本的 `src/parser.c` 和 `src/scanner.c`，升级时同步更新子模块、语法锁定清单及其校验值。

## 首次检出

在本仓库根目录执行以下命令。只需初始化第一层子模块，ArkTS 的嵌套测试夹具不参与构建。离线使用时先完成检出并准备好 CLI。

```sh
git -c core.autocrlf=false submodule update --init
git submodule status
npx --yes --package=tree-sitter-cli@0.25.10 tree-sitter --version
```

最后一条命令预热 npx 缓存。也可将 `BLOODCODEGRAPH_TREE_SITTER` 设为 0.25.10 可执行文件的绝对路径。准备工具本身不会联网或更新子模块。切换提交后重新执行子模块更新命令。

## 输入与输出

每次准备传入一个调用方独占、已存在且为空的系统临时目录 `out`，放在 Git 工作树和输入树之外。使用 `std.r#test.TempDir.with_prefix` 创建并用 `defer` 关闭，失败时丢弃整个临时目录。不同函数使用不同输出目录。不要将输出直接写进源码或缓存。编译前对临时输出运行对应的检查函数。

| 调用 | 输入与验证 |
| --- | --- |
| `bcgprep.stage_grammars(cache, out)` | 缓存路径为空时从本仓库 `vendor/` 生成。提供路径时只验证并复制缓存，校验失败直接报错。 |
| `bcgprep.prepare_grammars(cache, out)` | 从预生成缓存读取 8 个指纹，逐项校验并复制锁定的 83 个文件。忽略缓存中的其它文件。 |
| `bcgprep.generate_grammars(vendor, cli, out)` | 从 8 个直接检出的 `tree-sitter-*` 目录重建同一布局。需要 Git、Node.js 18+ 和 Tree-sitter CLI 0.25.10。传 CLI 绝对路径或空串，空串使用 npx 离线缓存。 |
| `bcgprep.check_grammars(out)` | 校验补丁、配置、版权文本、指纹及全部锁定产物。 |
| `bcgprep.prepare_grammar_packages(registry, nix, out)` | 从解包的注册表目录和独立 Nix 检出根复制 185 个锁定文件，输出按包名和版本分目录。 |
| `bcgprep.check_grammar_packages(out)` | 核验运行时、注册表和 Git Nix 的全部锁定文件。 |

Git 在父仓库中固定每个子模块的提交，`.gitmodules` 记录上游地址。`tools/grammars.lock` 以空格分列，整体 SHA-256 固定在 `GRAMMAR_LOCK`。来源行记录 URL、版本、Git 对象或归档 SHA-256 和许可证。`patch`、`raw`、`unit`、`registry`、`nix` 行分别给出本地补丁及配置、规范化前端输入、子模块产物、注册表和 Nix 文件的 SHA-256 与相对路径。`stamp` 保存输入指纹，仅在产物核验完成后写入。升级时同步更新子模块提交及对应的 `vendor` 行，逐项复核源文件、补丁和生成结果，再更新整锁摘要。CI 会比对检出的提交和上游 URL。

## 独立恢复

注册表包和 Nix 独立于这 8 个子模块。可直接使用已解包的离线输入，或按以下步骤准备。准备完成后即可断网运行，无需 Rust 程序或 Cargo。

1. 按锁中每条 `crate` 的第 4 列下载归档，用 `shasum -a 256` 比对第 3 列后再解包到同一 registry 根，保留第 2 列所示子目录。将 `BLOODCODEGRAPH_GRAMMAR_REGISTRY` 指向该根目录。
2. 从 `git` 行第 4 列的 Nix 仓库检出第 3 列的提交，禁用自动 CRLF 转换，核对 HEAD。将 `BLOODCODEGRAPH_GRAMMAR_NIX` 指向检出目录，不能替换为同版本注册表包。
3. 仅在使用外部 vendor 目录时，按 `vendor` 行第 4 列检出第 3 列的提交，子目录按第 2 列命名。Terraform 目录名与上游 HCL 仓库名不同。

生成路径只在临时副本中对 VB.NET 和 COBOL 的 grammar.js 及 COBOL scanner 统一 LF、应用补丁并生成 C。COBOL 补丁含 MSVC 固定长度数组改动。Terraform 取 `dialects/terraform/src`，ArkTS 保留 `common`，CFML 与 CFScript 各自保留 `src` 并共享 `cfml/common`。9 个编译单元中只有 Solidity 无 scanner。注册表侧保留 PHP 的 `php/src`、TypeScript 和 TSX 各自的目录及共享头文件。运行时用 `tree-sitter-0.26.10/src/lib.c` 和同包 include。tree-sitter-language 只记录来源与许可。

## 定向复核

在[工作区](build.md)环境运行 `"$BLOOD" test --engine native tools/grammars_tests.blood tools/parsers_tests.blood`。默认从子模块生成临时测试数据，覆盖缓存复制、补丁及生成文件损坏等情况。即使设置缓存，重建测试仍需语法源码和 CLI。可用以下变量指定等价只读输入。

- `BLOODCODEGRAPH_GRAMMAR_CACHE` 可选，指向带 8 个指纹及锁定文件的预生成目录。
- `BLOODCODEGRAPH_GRAMMAR_VENDOR` 指向 8 个子目录的父目录。
- `BLOODCODEGRAPH_TREE_SITTER` 指向 0.25.10 可执行文件。
- `BLOODCODEGRAPH_GRAMMAR_REGISTRY` 和 `BLOODCODEGRAPH_GRAMMAR_NIX` 分别指向解包根和固定提交的检出目录。

## 版权

补丁沿用 CodeGraph 提交 `15483713763f344ff30fb7df92bcf091c7bd9758` 的 MIT 声明，原文见 [LICENSE-CodeGraph](../tools/patches/LICENSE-CodeGraph)，同时复制到两个生成目录。保留各上游许可证、源码版权和运行时 Unicode 许可。Terraform 与 Erlang 为 Apache-2.0，再分发时附许可证，保留适用的 NOTICE 和修改说明。MIT 组件需保留版权及许可全文。cpp、java、kotlin-ng、lua、luau、objc、ruby、typescript 的 crate 仅提供 MIT 声明，准备目录保留 Cargo.toml，再分发前须从对应上游版本补齐许可全文和版权。生成目录和第三方 C、头文件、JSON 表均不提交。
