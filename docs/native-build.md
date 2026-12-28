# Tree-sitter 原生静态库

在[工作区](build.md)根目录使用 Blood 0.0.23、支持 C11 和 GNU11 的 `cc` 及 `ar`。探测程序需要在本机运行。当前已验证 Apple Silicon macOS。

首次使用先按[语法输入](grammars.md)初始化 7 个子模块并准备 Tree-sitter CLI、注册表包和 Nix。默认从 `vendor/` 重建，在系统临时目录内应用补丁，不改动子模块。

```sh
set -eu
export BLOOD_NO_VERDICT_CACHE=1
"$BLOOD" test --engine native tools/parsers_tests.blood
"$BLOOD" run bcgprep.main -- grammars
dir="target/grammars/$(cc -dumpmachine)"
cat "$dir/.prepared"
ar t "$dir/libbcg_ts.a"
```

Blood 清单的库搜索目录须位于包内。准备命令会将当前目标通过探测的头文件和静态库同步到 `src/native/grammars/`，供 `src/package.blood` 链接。此目录由工具维护，不提交。升级已有工作区或切换目标后重新运行上述 `grammars` 命令。

## 离线输入

注册表包和固定提交的 Nix 默认从本机 Cargo 缓存读取，无需 Rust 可执行文件。也可单独解包并指定以下路径。多个注册表共存时请明确选择包含全部锁定包的目录。

```sh
export BLOODCODEGRAPH_GRAMMAR_REGISTRY=/path/to/unpacked-crates
export BLOODCODEGRAPH_GRAMMAR_NIX=/path/to/tree-sitter-nix
"$BLOOD" run bcgprep.main -- grammars
```

如需跳过生成，可将 `BLOODCODEGRAPH_GRAMMAR_CACHE` 设为 `generate_grammars` 生成的完整目录。此缓存仅替代 7 个子模块的生成步骤，仍需注册表和 Nix 输入。缓存缺失或损坏会使构建失败。取消设置或设为空串即可恢复源码构建。需要使用独立源码目录时设置 `BLOODCODEGRAPH_GRAMMAR_VENDOR`。

## 链接与验收

每次调用会先移除该目标的 `.prepared`，校验来源锁和临时副本，再用 0.26.10 的 `src/lib.c` 构建运行时。每个 parser 和 scanner 单独编译，只加入各自的 src 头文件路径。首次使用、输入或工具链变更时运行一次，同一目标串行准备。

仅在命令成功且 `$dir/.prepared` 存在时使用产物。失败后旧库可能仍在。C 调用方使用 `-I"$dir/include"` 和 `#include <tree_sitter/api.h>`，在调用方目标文件之后链接 `"$dir/libbcg_ts.a"`。库内已含运行时。语言入口签名为 `const TSLanguage *tree_sitter_<id>(void)`，其中 csharp 使用 `c_sharp`，cobol 使用 `COBOL`。

[样例表](../tools/grammar_samples/native.tsv)按制表符依次保存语言键、语法 ID、根、命名后代和源码，源码中的 `\n` 表示换行。前 30 行对应 RustCodeGraph 的 NATIVE_GRAMMAR_REGISTRY，JSX 复用 JavaScript，TSX 独立。末行 CFScript 只验证辅助编译单元。探测程序链接刚生成的库，逐项检查 ABI 范围、语言设置、无错误语法树和预期节点，全部通过后才发布记录实际 ABI 的清单。
