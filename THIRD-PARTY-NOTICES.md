# 本地构建的第三方材料

本项目移植自 RustCodeGraph 2.9.13（hunzhiwange/rustcodegraph，d27ec27940225d253312b2c6df5116aa622c4e27）。原 MIT 声明和 Colby Mchenry 的版权见随附 LICENSE。以下路径相对本地制品根。

- Blood 0.0.23 及 walk、watch、regex、toml、jsonrpc（包提交 6397dbfa7800c6ea624bf0cdf3f4ba4e861b9e18）保留 MIT 全文和 Unicode License v3，见 licenses/Blood.txt 和 licenses/Unicode.txt。
- SQLite 3.50.2 合并源码来自 libsqlite3-sys 0.35.0。SQLite 为公有领域，源码分发请保留文件头。随包 MIT 文本见 licenses/libsqlite3-sys.txt。
- Tree-sitter 0.26.10、Unicode 数据、语法及扫描器的来源、版本、许可文本或包声明见 licenses/grammars.txt。语法以源码仓库 tools/grammars.lock 为准。VB.NET 和 COBOL 使用 CodeGraph 15483713763f344ff30fb7df92bcf091c7bd9758 的补丁并重新生成，保留 LICENSE-CodeGraph。
- Erlang 和 Terraform（HCL）使用 Apache-2.0。保留许可证和适用的 NOTICE，修改文件时标明变动。其他锁定语法采用 MIT，保留版权和许可全文。

**仅供本地使用。** cpp、java、kotlin-ng、lua、luau、objc、ruby、typescript 的锁定 crate 仅提供 MIT 声明。对外分发前须按对应上游版本补齐这八项的版权及许可全文，并核对适用的 NOTICE。生成制品不会自动完成此步骤。
