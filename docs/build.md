# 开发构建

使用 Blood 0.0.23 和 Clang 16 或更高版本。保留 Blood 可执行文件旁的
`std-store`。在包含 `workspace.blood` 的仓库根目录执行以下命令。
首次检出请先按[离线恢复说明](dependencies.md)准备五个 Blood 包。
如果编译器不在 PATH 中，先把 `BLOOD` 设为其绝对路径。

```sh
export BLOOD="${BLOOD:-blood}"
export BLOOD_NO_VERDICT_CACHE=1
"$BLOOD" --version
"$BLOOD" run bcgprep.main
mkdir -p target
"$BLOOD" build --dev bloodcodegraph.main -o target/bloodcodegraph
./target/bloodcodegraph --version
"$BLOOD" test --engine native src/main_tests.blood
"$BLOOD" test --engine native tools/main_tests.blood
```

工作区的两个入口独立构建。准备工具无参数
或使用 `check` 时检查工作区成员、包名和依赖目录类型，不下载依赖。
`src/` 是提供 CodeGraph API 的 `bloodcodegraph` 库包，原生链接和依赖由库声明。
`src/app/` 是依赖该库的 `bcgcli` 可执行包，负责提供系统能力并分派命令。
构建入口仍为 `bloodcodegraph.main`。仅引用库时无需 CLI 入口或准备工具。

产品版本只在 `src/main.blood` 的 `bloodcodegraph.VERSION` 定义。
修改后重新构建。运行时无需工作区清单。首参数为 `version`、`-v`、
`-V`、`-version` 或 `--version` 时，标准输出只含版本号和换行。
