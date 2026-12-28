# 离线恢复 Blood 包

Blood 0.0.23 的工作区装载依赖已声明的成员。首次检出或缺少成员时，先在仓库根执行下面的自举步骤。需要 Blood 及其 std-store 和系统 tar。准备工具只使用标准库，运行时从本地读包。

## 准备离线输入

来源为相邻 Blood 仓库的提交 `6397dbfa7800c6ea624bf0cdf3f4ba4e861b9e18`。有该提交时工具可直接调用 Git，无需预制归档。要在没有相邻仓库的机器上使用，可在源机器生成以下文件，再将其按原名放到目标仓库的 `target/`。

```sh
rev=6397dbfa7800c6ea624bf0cdf3f4ba4e861b9e18
mkdir -p target
git -C ../blood archive --format=tar "$rev" LICENSE UNICODE-LICENSE.txt \
  pkg/walk pkg/watch pkg/regex pkg/toml pkg/jsonrpc > "target/blood-$rev.tar"
(cd target && shasum -a 256 -c ../tools/packages.lock)
```

`tools/packages.lock` 固定完整 tar 的 SHA-256 和提交号，覆盖所有包、路径、文件类型和许可文本。使用原始归档，重新打包或改变 Git 的 tar.umask 可能改变摘要。工具优先使用上述文件，校验失败直接退出。请从原始来源重新取得归档，保留仓库中的锁文件。

## 空缓存自举

在仓库根设置 `BLOOD` 为编译器绝对路径。临时工作区只装载工具，编译出的程序在实际仓库根执行。这样首次恢复时无需改写工作区清单。

```sh
(
  set -eu
  boot=$(mktemp -d)
  trap 'rm -rf "$boot"' EXIT
  cp -R tools "$boot/"
  printf '%s\n' 'Workspace { toolchain: "0.0.23", members: ["tools"] }' > "$boot/workspace.blood"
  (cd "$boot" && "$BLOOD" build --dev bcgprep.main -o prep)
  "$boot/prep" packages
)
```

恢复后可在仓库根重复执行 `"$BLOOD" run bcgprep.main -- packages`。工具先校验归档，再在临时目录解包，首次创建时整体移入 `pkg/`。已有目录逐项核对文件类型和内容，所有同名项一致后才补齐缺项。冲突时请保留手工改动并将冲突项移出后再自举。不要并发写入目标目录。归档和恢复目录均不入库。

## 来源和许可

- `walk` 提供目录遍历和忽略规则，`watch` 提供文件监听并依赖 `walk`。两者使用原包声明的系统接口。
- `regex`、`toml`、`jsonrpc` 分别用于正则匹配、配置解析和协议编解码，不授予额外能力。
- 五个包随附 Blood 的 MIT 许可（Copyright (c) 2026 Anomaly）。正则包含 Unicode 数据。再分发时随包保留完整的 `pkg/LICENSE` 和 `pkg/UNICODE-LICENSE.txt`（Unicode License v3）及原有声明。
