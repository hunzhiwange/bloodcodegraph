#!/usr/bin/env bash
set -euo pipefail

version=${1:?expected version}
[[ $version =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]
cd target/release
stage=$(mktemp -d)
trap 'rm -rf "$stage"' EXIT
for platform in linux-x64 linux-arm64 darwin-arm64; do
  archive="bloodcodegraph-$version-$platform.tar.gz"
  sha256sum -c "$archive.sha256"
  mkdir "$stage/$platform"
  tar -xzf "$archive" -C "$stage/$platform"
  test -x "$stage/$platform/bin/bloodcodegraph"
done

mkdir "$stage/package"
cd "$stage/package"
cp ../linux-x64/{README.md,README.zh-CN.md,LICENSE,THIRD-PARTY-NOTICES.md} .
cp -R ../linux-x64/licenses .
for platform in linux-x64 linux-arm64 darwin-arm64; do
  diff -qr licenses "../$platform/licenses"
  cp "../$platform/bin/bloodcodegraph" "$platform"
done
cat > package.json <<EOF
{
  "name": "bloodcodegraph",
  "version": "$version",
  "description": "Local code graph CLI and MCP server for Linux x64/arm64 and Apple Silicon",
  "license": "MIT",
  "repository": {"type":"git","url":"git+https://github.com/hunzhiwange/bloodcodegraph.git"},
  "os": ["linux", "darwin"],
  "cpu": ["x64", "arm64"],
  "bin": {"bloodcodegraph":"run.sh"}
}
EOF
cat > run.sh <<'EOF'
#!/bin/sh
set -eu
dir=$(dirname "$(node -p 'require("fs").realpathSync(process.argv[1])' "$0")")
case "$(uname -s)-$(uname -m)" in
  Darwin-arm64) platform=darwin-arm64 ;;
  Linux-x86_64) platform=linux-x64 ;;
  Linux-aarch64) platform=linux-arm64 ;;
  *) echo 'Supported: Linux x64/arm64 or macOS arm64' >&2; exit 1 ;;
esac
exec "$dir/$platform" "$@"
EOF
chmod +x run.sh
npm pack --pack-destination "$OLDPWD"
cd - >/dev/null
npm install --prefix "$stage/test" --offline --no-audit --no-fund --ignore-scripts "./bloodcodegraph-$version.tgz"
test "$("$stage/test/node_modules/.bin/bloodcodegraph" --version)" = "$version"
sha256sum "bloodcodegraph-$version.tgz" > "bloodcodegraph-$version.tgz.sha256"
