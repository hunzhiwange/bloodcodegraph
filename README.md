# BloodCodeGraph

**English** | [简体中文](README.zh-CN.md)

BloodCodeGraph builds a local graph of your codebase. Written in Blood, it provides a library, a CLI, and an MCP server over stdio. Each project stores its index in `.bloodcodegraph/bloodcodegraph.db`, separate from RustCodeGraph. A built-in lightweight parser indexes declarations and calls in `.blood` files without a Blood compiler. Existing databases are not migrated.

## Install the native bundle

After [building from source](#build-from-source-offline), run the following commands from the repository root. If you already have a bundle, replace `target/dist/.` with the path to the directory containing `bin/` and `licenses/`, ending in `/.`. Use a new, dedicated installation directory and keep the bundled documentation.

Running the binary requires no administrator privileges, Rust, Node.js, Blood, or system installation of SQLite.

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

## Index and query a project

Create a temporary Python project, index it, search for a function, and sync the index.

```sh
project=$(mktemp -d)
printf '%s\n' 'def delivery_probe(): return 42' > "$project/main.py"
bloodcodegraph init -i -q "$project"
bloodcodegraph query delivery_probe -j -p "$project"
bloodcodegraph sync "$project"
```

The user running BloodCodeGraph needs read access to the source files and write access to the project’s index directory. The index may contain source snippets. Restrict access, exclude it from version control, and expose only the projects that trusted clients need. The default watch mode can start a shared process that uses a local socket or a loopback port on Windows.

## Connect an MCP client

In your client’s stdio configuration, set `command` to the absolute path of the installed executable. Set `args` to the arguments shown below, replacing `$project` with the project path. Direct mode uses newline-delimited JSON-RPC over standard input and output and requires no background watcher.

```sh
bloodcodegraph serve --mcp --no-watch -p "$project"
```

After initialization, call `bloodcodegraph_search` with `{"query":"delivery_probe"}`. To expose only the search and node tools, set `BLOODCODEGRAPH_MCP_TOOLS=search,node`.

The CLI’s `install` and `uninstall` commands manage MCP configuration for Codex, Cursor, and opencode. They modify user or project settings. Skip both commands if you configure your client manually.

## Uninstall

Stop the clients and related services, then remove the MCP entries and `PATH` changes you added. To delete the example index, verify the project path before running `bloodcodegraph uninit -f -p "$project"`.

To remove the program, delete the dedicated installation directory you created above. Other projects retain their indexes. There is no online distribution or update channel.

## Build from source offline

All paths are relative to the repository root. Install Blood 0.0.23 with its bundled `std-store`, Clang 16 or later, system development headers, `cc`, `ar`, and `tar`. Set `BLOOD` to the compiler’s absolute path. The preparation steps read dependencies, write to the workspace and temporary directory, and run native probes.

Prepare the inputs before going offline. The linked build guides are in Chinese.

1. Follow the [Blood package restoration guide](docs/dependencies.md) to place the pinned tar archive in `target/` and run the cold-cache bootstrap step (空缓存自举). Workspace commands fail to load if `pkg/` is missing.
2. Place the [SQLite archive](docs/sqlite.md) `libsqlite3-sys-0.35.0.crate` in `target/`. If the file is missing from the default location, the preparation tool attempts a download. Set `BLOODCODEGRAPH_SQLITE_ARCHIVE` to an explicit local path for offline use.
3. While online, run `git -c core.autocrlf=false submodule update --init` to check out the seven grammar repositories under `vendor/`. Install Node.js 18 or later and Tree-sitter CLI 0.25.10. Follow the [grammar input guide](docs/grammars.md) to prepare the registry packages and Nix sources. By default, the build generates grammars from this repository’s submodules without requiring RustCodeGraph. If you have a verified cache of generated grammars, see the [native build guide](docs/native-build.md) for how to specify its path.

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

The `dist` command packages only the native executable, documentation, and licenses. It refuses to overwrite `target/dist`. Move the previous bundle before rebuilding. If `target/grammar-notices.txt` is missing, rerun the `grammars` step. See `src/main.blood` for the version and the [third-party notices](THIRD-PARTY-NOTICES.md) for gaps in license documentation.

## Platform coverage

| Platform | Local verification |
| --- | --- |
| macOS arm64 | Native build, Unix socket fallback for long paths, and endpoint cleanup |
| Linux | No native run recorded for this version |
| Windows | Untested. Blood support is experimental. SQLite probing and directory swaps still have limitations. Use `bloodcodegraph.exe`. Port conflicts still need testing on Windows. |

Manual CI uses self-hosted native runners labeled `blood-0.0.23`. Run it only on trusted branches. Preinstall Bash, Blood, and the tools listed above. Set `BCG_INPUTS` to the absolute path of the directory containing both archives. The runner must also provide the Tree-sitter CLI, registry packages, and Nix inputs.

CI checks out the submodules and rebuilds from source, ignoring external vendor and grammar cache paths. It does not upload artifacts. See the [parity report](docs/parity.md) for the scope of differential testing.
