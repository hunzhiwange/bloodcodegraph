# 准备 SQLite 3.50.2

在仓库根使用 Blood 0.0.23。空工作区先按 [依赖自举](dependencies.md) 恢复包。若产品已经声明尚未生成的 C 源，在同一个自举子 shell 中紧接 `"$boot/prep" packages` 执行 `"$boot/prep" sqlite`。工作区可装载时按以下顺序执行，后续再准备语法。

```sh
"$BLOOD" run bcgprep.main -- packages
"$BLOOD" run bcgprep.main -- sqlite
```

需要 tar、cc 和系统开发头文件。离线时将原始 [libsqlite3-sys-0.35.0.crate](https://static.crates.io/crates/libsqlite3-sys/libsqlite3-sys-0.35.0.crate) 放入 `target/`，或用 `BLOODCODEGRAPH_SQLITE_ARCHIVE` 指向该文件。默认归档缺失时工具用 curl 从上述地址下载，校验后缓存到 `target/`。本地文件损坏时直接报错。可在默认缓存目录执行 `shasum -a 256 -c ../tools/sqlite.lock`。锁值来自 RustCodeGraph 基准 d27ec279 的 Cargo.lock，无需 Cargo、Rust 可执行文件或系统 sqlite3。

工具先在独立目录校验归档，再取出 sqlite3.c、sqlite3.h、sqlite3ext.h 和包根 LICENSE。SQLite 合并源码为公有领域，保留文件中的声明和随包的 rusqlite MIT 许可。分发时一并保留这些文本。

产品应编译 `target/sqlite/sqlite3.c`，包含 `target/sqlite/`，沿用探测参数 `-DSQLITE_THREADSAFE=1 -DSQLITE_ENABLE_FTS5`。探测程序实际链接该源码，在内存库验证版本、线程、表达式索引、外部内容触发器、Unicode MATCH、重建和删除。探测成功才发布到专用目录 `target/sqlite/`。请勿在其中存放其他文件。内容相同时跳过编译和替换，内容变化时原子交换目录，旧目录随临时文件清理。macOS 使用 renamex_np，Linux 使用 renameat2。平台或文件系统不支持交换时更新失败并保留原目录。当前仅在 Apple Silicon macOS 验证，Windows 尚未适配该探测命令和目录交换。
