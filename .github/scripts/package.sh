#!/usr/bin/env bash
set -euo pipefail

test "$PLATFORM" = "$(node -p 'process.platform + "-" + process.arch')"
exe=bloodcodegraph
if [[ $PLATFORM == win32-* ]]; then exe=bloodcodegraph.exe; fi
version=$(target/dist/bin/"$exe" --version | tr -d '\r')
[[ $version =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]
if [[ ${GITHUB_REF_TYPE:-} == tag && $GITHUB_REF_NAME != "v$version" ]]; then
  echo "Tag does not match binary version $version" >&2
  exit 1
fi

while read -r kind name hash url license file; do
  if [[ $kind == crate && $file == Cargo.toml ]]; then
    cp .github/licenses/"$name"-LICENSE* target/dist/licenses/
  fi
done < tools/grammars.lock

home=$(mktemp -d)
trap 'rm -rf "$home"' EXIT
mkdir -p target/release
base="target/release/bloodcodegraph-$version-$PLATFORM"
if [[ $PLATFORM == win32-* ]]; then
  python -m zipfile -c "$base.zip" target/dist/*
  python -m zipfile -e "$base.zip" "$home/local"
  archive="$base.zip"
else
  archive="$base.tar.gz"
  COPYFILE_DISABLE=1 tar -czf "$archive" -C target/dist .
  mkdir "$home/local"
  tar -xzf "$archive" -C "$home/local"
fi
(cd target/release && shasum -a 256 "${archive##*/}" > "${archive##*/}.sha256")
cd "$home"
export HOME="$home" USERPROFILE="$home" BLOODCODEGRAPH_NO_DAEMON=1
mkdir example
echo 'def delivery_probe(): return 42' > example/main.py
bin="$home/local/bin/$exe"
"$bin" init -i -q example
"$bin" query delivery_probe -j -p example | grep -F delivery_probe
printf '%s\n' '{"jsonrpc":"2.0","id":1,"method":"initialize","params":{}}' \
  '{"jsonrpc":"2.0","id":2,"method":"tools/call","params":{"name":"bloodcodegraph_search","arguments":{"query":"delivery_probe"}}}' |
  "$bin" serve --mcp --no-watch -p example | grep -F delivery_probe
