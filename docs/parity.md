# 跨入口差分与覆盖范围

基准为 RustCodeGraph 2.9.13 的 `d27ec27940225d253312b2c6df5116aa622c4e27`。冻结数据和采样规则见 [tests/reference](../tests/reference/README.md)。本次在 Apple Silicon macOS、Blood 0.0.23 上验证。下面的覆盖表同时列出既有定向测试，不能据此推断每个语言和每个框架都做过 Rust 双跑。

## 复验

在仓库根设置好 BLOOD 后运行。加 `--show-output` 可见各场景计数和耗时。

```sh
set -eu
export BLOOD_NO_VERDICT_CACHE=1
mkdir -p target
"$BLOOD" build --dev bloodcodegraph.main -o target/bloodcodegraph
export BCG_BIN="$PWD/target/bloodcodegraph"
"$BLOOD" test --engine native src/integration/compare_tests.blood
```

[比较器](../src/integration/compare.blood) 只由 [测试](../src/integration/compare_tests.blood) 引用。测试借用 syntax 命名空间读取私有的原生句柄计数。子进程驱动使用系统 Python 3 标准库，按绝对路径启动本次构建的程序。项目和 HOME 在新建的临时目录内，子进程环境只提供系统 PATH、独立 HOME 和测试所需的 Blood 配置。未提供 Rust 程序或其环境变量。SQLite 只读比较发生在写进程退出后。另将可执行文件单独复制到临时目录，PATH 仅含该目录，HOME 与项目互为同级目录。版本、初始化、查询和调用方命令均成功，outer 的 JSON 与冻结记录一致。

按冻结规则映射品牌、根目录、已验证的版本和时间。保留换行、退出码、错误流、数组顺序和重复边。MCP 初始化省略 instructions，工具列表按原顺序取 name。进度按逻辑阶段汇总，Blood 在同一事务内交错抽取与写入，阶段标题不表示独立事务或精确计时边界。

| 场景 | 比较数 | 未解释差异 |
| --- | ---: | ---: |
| unindexed | 2 | 0 |
| basic | 12 | 0 |
| overload | 6 | 0 |
| seed | 1 | 0 |
| modify / modifyFull | 8 / 9 | 0 |
| add / addFull | 8 / 9 | 0 |
| delete / deleteFull | 9 / 9 | 0 |
| 安装预览 / 直连与共享 MCP | 3 / 6 | 0 |
| 初始混合图 / 别名改指 | 52 / 52 | 0 |
| 删除实现 / 恢复实现 | 44 / 52 | 0 |
| FastAPI 路由改名 / 恢复 | 50 / 52 | 0 |
| 撤销事件注册 / 恢复 | 50 / 52 | 0 |

前十项共 65 次进程调用和 8 次有序图读取。安装比较三个配置，使用 Cursor 生成的参数启动服务。协议比较六帧，两个共享客户端核对同一 PID，另查空闲退出。错误请求检查 JSON-RPC 外层、isError 和完整文本。

混合图计数为节点行、边行、独立预期调用行及两个项目的查询结果之和。每步都在另一个新根全量索引，比较两库的 ID、位置、签名、端点、元数据与来源，再检查空同步不改图。库另查两次打开的调用方向、位置、路径、排名和逐页 ID。改指再导出只修改一个文件，连同未变的调用方重建 5 个节点。大文件用 136363 字节 TSX，连续全量两次实测 64 ms 和 104 ms，各 5 个节点、5 条边。方法范围为第 3 至 11 行，解析器和树的存活计数每轮回到初值。耗时为一次本机观测。

## Rust 门面

对照 src/index 下的 70 个公开方法。表中测试路径相对 src，省略 `_tests.blood`。独立模块和合并返回值按行为对应。

| Rust 方法 | Blood 入口及验证 |
| --- | --- |
| init, init_sync, open, open_sync, is_initialized, get_project_root, close, destroy, uninitialize | CodeGraph 生命周期，api/project、index/sync、integration/compare |
| index_all, index_all_with_progress, index_files, is_indexing | api/indexing，index/build、integration/compare 检查进度回调及失败复位 |
| sync, try_sync, sync_with_progress, try_sync_with_progress, sync_watch_batch_with_progress, get_changed_files | api/sync，index/sync、integration/compare |
| get_stats, get_backend, get_journal_mode, get_index_build_info, get_last_indexed_at, is_index_stale | status 的 stats、journal_mode、版本戳和 CLI 的 sqlite 后端，api/project、integration/compare。SDK 对已索引但缺版本戳的库要求重建，普通状态警告只报告已知旧版本 |
| extract_from_source, resolve_references, resolve_references_batched | extract.extract_from_source、resolve.resolve_and_persist 和 resolve.resolve_batches，extract/file、resolve/run |
| get_detected_frameworks, reinitialize_resolver | api/query、resolve/context、index/sync。Rust 重置方法为空操作，Blood 每次构建重新创建解析上下文 |
| get_node, get_nodes_in_file, get_nodes_by_kind, get_nodes_by_name, search_nodes, get_file, get_files, get_outgoing_edges, get_incoming_edges | api/query、index/build、integration/compare |
| get_project_name_tokens, get_top_route_file, get_routing_manifest | api/query 的名称、唯一端点和排序测试 |
| get_context, traverse, get_call_graph, get_type_hierarchy, find_usages, get_callers, get_callees, get_impact_radius, find_path | api/graph、graph/traverse、integration/compare |
| get_ancestors, get_children, get_file_dependencies, get_file_dependents, find_circular_dependencies, find_dead_code, get_node_metrics | api/graph |
| get_code, find_relevant_context, build_context, optimize, clear | context/select、context/format、api/project |
| watch, unwatch, is_watching, is_watcher_degraded, get_watcher_degraded_reason, get_pending_files, wait_until_watcher_ready | watch/runtime、watch/policy、mcp/engine |

## 注册表与命令

| 范围 | 键 | 定向测试 |
| --- | --- | --- |
| 31 个原生键 | typescript, tsx, javascript, jsx, python, go, rust, java, c, cpp, csharp, php, ruby, swift, kotlin, dart, pascal, scala, lua, r, luau, objc, nix, terraform, solidity, erlang, vbnet, cobol, cfml, arkts, blood | extract/registry 逐键比较直接抽取和统一入口 |
| 专用格式与回退 | razor, svelte, vue, astro, liquid, yaml, twig, xml, properties, unknown | extract/detect、components、resources、file、fallback，model/types |
| 框架 1–8 | laravel, drupal, express, nestjs, react, svelte, vue, astro | framework/rails、server、client |
| 框架 9–17 | django, flask, fastapi, rails, spring, play, go, rust, aspnet | framework/pyweb、rails、spring、backend |
| 框架 18–24 | swiftui, uikit, vapor, swift-objc-bridge, react-native-bridge, expo-modules, fabric-view | framework/apple、mobile、registry |
| 动态 1–7 | ArkTS state, Erlang behaviours, Terraform state, Field callbacks, Closures, Sockets, Event emitters | dispatch/extra、events、socket |
| 动态 8–15 | Redux thunks, RTK Query, Vue stores, Celery, Sidekiq, MediatR, Spring events, Laravel events | dispatch/store、jobs、bus |
| 动态 16–24 | HTTP routes, Message queues, Tauri commands, Tauri events, React render, JSX children, Vue templates, SvelteKit loads, Pascal forms | dispatch/http、queue、tauri、react、templates |
| 动态 25–29 | Go interfaces, Flutter builds, C++ overrides, Interface overrides, Kotlin actuals | dispatch/go、overrides |
| 动态 30–36 | React Native events, Fabric bindings, Expo modules, React Native bindings, MyBatis, Go gRPC, Gin middleware | dispatch/mobile、extra、go、rebuild |
| 项目与帮助 | init, uninit, index, sync, watch, status, unlock, version, help | cli/project、args、main |
| 查询 | query, explore, node, files, callers, callees, impact, affected | cli/query、tools/explore、integration/compare |
| 服务与配置 | serve, install, uninstall | mcp/direct、daemon/proxy、cli/install、integration/compare |
| 维护与开发 | upgrade, prepare-release, extract-release-notes, agent-eval, add-lang | cli/upgrade、release、eval、languages、commands |
