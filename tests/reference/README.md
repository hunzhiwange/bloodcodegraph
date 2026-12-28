# RustCodeGraph 2.9.13 行为样本

基准提交为 `d27ec27940225d253312b2c6df5116aa622c4e27`。在 macOS 上独立采集两轮，每轮 10 个场景、65 次进程调用和 8 次图读取。两轮结果一致。日常测试直接读固定文件，复核时单独运行 Rust，禁止自动更新期望。

## 回放

在仓库根核对基准。使用与该提交对应的干净构建。

```sh
export REF="$PWD/../rustcodegraph/target-dir/debug/rustcodegraph"
test "$(git -C ../rustcodegraph rev-parse HEAD)" = d27ec27940225d253312b2c6df5116aa622c4e27
test "$("$REF" --version)" = 2.9.13
unset RUSTCODEGRAPH_DIR
```

1. 每轮新建临时目录和独立 HOME，清除继承的 `RUSTCODEGRAPH_*` 变量。按 `cases.json` 的 scenarios 数组顺序执行。以 project 为子目录名兼工作目录，相同名称沿用同一个目录。inputs 相对本 README，按文件名复制或覆盖到项目根。前缀 `-` 表示从临时项目删除该文件。
2. 每个 step 为 `[命令键, 期望键]`。用 `$REF` 加 argv 中的参数数组执行，将 `<ROOT>` 换成临时项目绝对路径。分别捕获标准流和退出码。未索引 query 应退出 1，stdout 为空，错误写入 stderr。query 和 status 各自执行前后核对目录条目、文件内容及修改时间，不能出现索引目录。
3. default 和 selected 分别设置 mcp 中对应的工具变量（默认传空串）并禁用 daemon。将 stdin 数组逐条编码为单行 JSON，加换行后关闭输入。其他命令使用空输入。
4. graph 步骤在进程退出后只读打开项目内的 `.rustcodegraph/rustcodegraph.db`，执行 graph 中两条 SQL。行数组按 SELECT 列顺序保存，按 ORDER BY 比较，保留重复行。每轮结束清理所有临时目录。
5. 每步单独查 `expected.json`。完全相同的结果共用最早出现的键，仍须执行每一步。分别用两个新根回放并逐项核对，不能只对比两轮。

## 比较范围

- 对文本保留换行、制表符、错误及进度输出。只替换项目根、init 和 sync 的整数毫秒耗时、status 的非空 lastIndexed（须符合 `YYYY-MM-DDTHH:mm:ss.sssZ`）。保留 null。成功的 -j 标准输出按 JSON 值比较，保留数组顺序。
- MCP 按行解析，初始化响应省略 instructions，tools/list 仅取各工具 name，保留响应外层和顺序。默认 8 个工具，白名单 `node,search` 返回 search、node。
- Rust 复采保留原品牌和版本。跨产品比较时分别验证产品版本，再映射品牌、工具前缀和索引目录名。节点 ID、边端点、位置、来源、排名及退出码均须精确匹配。

## 关键观测

基础项目有 1 个文件、3 个节点、3 条边。第 2 行 outer 在列 33 调用第 1 行 inner。重载输入仅第 3 行实现进入索引。

seed 后依次修改 outer 为两次调用、增加导入 outer 的 extra.ts、删除 extra.ts。每步 sync 仅报告对应类别的 1 个文件。两次调用仍只存一条 calls 边。新增后有 2 个文件、6 个节点、8 条边，删除后 extra 查询恢复为空数组。三个阶段的 status、query、callers、node、explore、extra 和 graph 均与对应 Full 场景一致。
