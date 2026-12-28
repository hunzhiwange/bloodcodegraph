# Tree-sitter 原生输入

基准为 RustCodeGraph 2.9.13 的 `d27ec27940225d253312b2c6df5116aa622c4e27`。准备函数位于 `tools/grammars.blood`，从仓库根调用。它们返回空字符串表示成功，失败返回路径或诊断。编译和 `bcgprep grammars` 入口由任务 22 接入。

## 输入与输出

每次准备传入一个调用方独占、已存在且为空的系统临时目录 `out`，放在 Git 工作树和输入树之外。使用 `std.r#test.TempDir.with_prefix` 创建并用 `defer` 关闭，失败时丢弃整个临时目录。不同函数使用不同输出目录。不要将输出直接写进源码或缓存。编译前对临时输出运行对应的检查函数。

| 调用 | 输入与验证 |
| --- | --- |
| `bcgprep.prepare_grammars(cache, out)` | 从已准备的 `.grammar-build` 读取 7 个指纹，逐项校验并复制锁定的 75 个文件。忽略缓存中的其它文件。 |
| `bcgprep.generate_grammars(vendor, cli, out)` | 从 7 个直接检出的 `tree-sitter-*` 目录重建同一布局。需要 Git、Node.js 18+ 和 Tree-sitter CLI 0.25.10。传 CLI 绝对路径或空串，空串使用 npx 离线缓存。 |
| `bcgprep.check_grammars(out)` | 校验补丁、配置、版权文本、指纹及全部锁定产物。 |
| `bcgprep.prepare_grammar_packages(registry, nix, out)` | 从解包的注册表目录和独立 Nix 检出根复制 185 个锁定文件，输出按包名和版本分目录。 |
| `bcgprep.check_grammar_packages(out)` | 核验运行时、注册表和 Git Nix 的全部锁定文件。 |

`tools/grammars.lock` 以空格分列。整体 SHA-256 固定在 `GRAMMAR_LOCK`。来源行记录 URL、版本、Git 对象或归档 SHA-256 和许可证。`patch`、`raw`、`unit`、`registry`、`nix` 行分别给出本地补丁及配置、规范化前端输入、子模块产物、注册表和 Nix 文件的 SHA-256 与相对路径。`stamp` 保存参考脚本计算的输入指纹，仅在产物核验完成后写入。更新时须从固定来源重新核对每项，再更新整锁摘要。

## 独立恢复

可以直接使用已解包的离线输入。冷启动时按锁中每条 `crate` 的第 4 列下载到独立目录，用 `shasum -a 256` 比对第 3 列后再解包到同一 registry 根，保留第 2 列所示子目录。按 `git` 和 `vendor` 行第 4 列检出第 3 列的提交，禁用自动 CRLF 转换，核对 HEAD。Nix 使用独立目录，不能替换为同版本注册表包。vendor 下按第 2 列命名，Terraform 目录名与上游 HCL 仓库名不同。无需递归检出 ArkTS 的测试夹具。预先准备 CLI 后即可断网运行，无需 Rust 程序或 Cargo。

生成路径只在临时副本中对 VB.NET 和 COBOL 的 grammar.js 及 COBOL scanner 统一 LF、应用补丁并生成 C。COBOL 补丁含 MSVC 固定长度数组改动。Terraform 取 `dialects/terraform/src`，ArkTS 保留 `common`，CFML 与 CFScript 各自保留 `src` 并共享 `cfml/common`。8 个编译单元中只有 Solidity 无 scanner。注册表侧保留 PHP 的 `php/src`、TypeScript 和 TSX 各自的目录及共享头文件。运行时用 `tree-sitter-0.26.10/src/lib.c` 和同包 include。tree-sitter-language 只记录来源与许可。

## 定向复核

在 [工作区](build.md) 环境运行 `"$BLOOD" test --engine native tools/grammars_tests.blood`。测试同时覆盖缓存和重建，默认读取相邻基准的 `.grammar-build`、`vendor`、本机 Cargo 缓存及离线 npx。可用以下变量指定等价只读输入。

- `BLOODCODEGRAPH_GRAMMAR_CACHE` 指向已准备的基准目录。
- `BLOODCODEGRAPH_GRAMMAR_VENDOR` 指向 7 个子目录的父目录。
- `BLOODCODEGRAPH_TREE_SITTER` 指向 0.25.10 可执行文件。
- `BLOODCODEGRAPH_GRAMMAR_REGISTRY` 和 `BLOODCODEGRAPH_GRAMMAR_NIX` 分别指向解包根和固定提交的检出目录。

## 版权

补丁沿用 CodeGraph 提交 `15483713763f344ff30fb7df92bcf091c7bd9758` 的 MIT 声明，原文见 [LICENSE-CodeGraph](../tools/patches/LICENSE-CodeGraph)，同时复制到两个生成目录。保留各上游许可证、源码版权和运行时 Unicode 许可。Terraform 与 Erlang 为 Apache-2.0，再分发时附许可证，保留适用的 NOTICE 和修改说明。MIT 组件需保留版权及许可全文。cpp、java、kotlin-ng、lua、luau、objc、ruby、typescript 的 crate 仅提供 MIT 声明，准备目录保留 Cargo.toml，再分发前须从对应上游版本补齐许可全文和版权。生成目录和第三方 C、头文件、JSON 表均不提交。
