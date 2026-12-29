"""Install Blood and restore locked build inputs on GitHub-hosted runners."""

import hashlib
import os
from pathlib import Path
import shutil
import struct
import subprocess
import tarfile
import tempfile
import zipfile


BLOOD = "https://github.com/anomalyco/blood"
# GitHub release asset digests for v0.0.23, keyed by RUNNER_OS and RUNNER_ARCH.
RELEASES = {
    ("Linux", "X64"): ("linux-x86_64.tar.gz", "22bc7b4896607dfc0d69dab91db54416b94367b81646e77d12054f682866ec9a"),
    ("Linux", "ARM64"): ("linux-arm64.tar.gz", "d91624e00ac7560d213b17b6e0e44bd147710971a15a4fbd6985bf6efb506d7e"),
    ("macOS", "ARM64"): ("macos-arm64.tar.gz", "f211878a859e2c230a952092a10b07979783afc18d68ab321f4ea927c3e34355"),
    ("Windows", "X64"): ("windows-x86_64.zip", "5db3eb5c56217271f373b0000e5e6f8943a2eb22bf043af9d9da8aa95a2869dc"),
}


def verify(path, digest):
    with path.open("rb") as file:
        actual = hashlib.file_digest(file, "sha256").hexdigest()
    if actual != digest:
        raise ValueError(f"SHA-256 mismatch for {path}: expected {digest}, got {actual}")


def download(url, path, digest):
    print(f"Fetching {path.name}", flush=True)
    subprocess.run(["curl", "-fsSL", "--retry", "3", "--retry-all-errors", "--proto", "=https",
                    "--output", path, url], check=True)
    verify(path, digest)


def unpack_blood(archive, root):
    if archive.suffix == ".zip":
        # Windows ships bin/ and share/ as siblings. As in upstream install.ps1,
        # restore the K2 proof mtimes from .NET UTC ticks in ZIP entry order.
        with zipfile.ZipFile(archive) as release:
            release.extractall(root)
            ticks = struct.iter_unpack("<q", release.read(".blood-proof-mtimes"))
            proofs = (root / n for n in release.namelist() if "/proofs/" in n)
            for proof, (stamp,) in zip(proofs, ticks, strict=True):
                ns = (stamp - 621355968000000000) * 100
                os.utime(proof, ns=(ns, ns))
        return root / "bin" / "blood.exe"

    # Native tar preserves nanosecond PAX mtimes without a float conversion.
    bin_dir = root / "bin"
    bin_dir.mkdir()
    subprocess.run(["tar", "-xzf", archive, "-C", bin_dir], check=True)
    return bin_dir / "blood"


def install_blood(root):
    suffix, digest = RELEASES[os.environ["RUNNER_OS"], os.environ["RUNNER_ARCH"]]
    archive = root / f"blood-0.0.23-{suffix}"
    download(f"{BLOOD}/releases/download/v0.0.23/{archive.name}", archive, digest)
    exe = unpack_blood(archive, root)
    subprocess.run([exe, "--version"], check=True)
    return exe.parent


def fetch_commit(repo, url, rev):
    subprocess.run(["git", "init", "-q", repo], check=True)
    subprocess.run(["git", "-C", repo, "fetch", "--depth=1", "--no-tags", url, rev], check=True)


def restore_archives(root):
    digest, name = Path("tools/packages.lock").read_text(encoding="utf-8").split()
    rev = name.removeprefix("blood-").removesuffix(".tar")
    repo = root / "blood"
    fetch_commit(repo, BLOOD, rev)
    archive = root / name
    subprocess.run(["git", "-C", repo, "-c", "core.autocrlf=false", "-c", "tar.umask=0002",
                    "archive", "--format=tar", f"--output={archive}", rev, "LICENSE",
                    "UNICODE-LICENSE.txt", "pkg/walk", "pkg/watch", "pkg/regex",
                    "pkg/toml", "pkg/jsonrpc"], check=True)
    verify(archive, digest)

    digest, name = Path("tools/sqlite.lock").read_text(encoding="utf-8").split()
    sqlite = root / name
    download(f"https://static.crates.io/crates/libsqlite3-sys/{name}", sqlite, digest)
    target = Path("target")
    target.mkdir(exist_ok=True)
    for path in (archive, sqlite):
        shutil.copyfile(path, target / path.name)


def restore_grammars(root):
    registry = root / "registry"
    lines = Path("tools/grammars.lock").read_text(encoding="utf-8").splitlines()
    rows = [line.split() for line in lines if line.strip()]
    for kind, name, digest, *fields in rows:
        if kind == "crate":
            archive = root / f"{name}.crate"
            download(fields[0], archive, digest)
            with tarfile.open(archive) as crate:
                crate.extractall(registry, filter="data")

    [git_row] = [row for row in rows if row[0] == "git"]
    _, name, rev, url, *_ = git_row
    nix = root / name
    fetch_commit(nix, url, rev)
    subprocess.run(["git", "-C", nix, "-c", "core.autocrlf=false", "checkout", "-q", "--detach", rev], check=True)
    for kind, digest, path, *_ in rows:
        if kind in ("registry", "nix"):
            verify((registry if kind == "registry" else root) / path, digest)
    return registry, nix


def main():
    root = Path(tempfile.mkdtemp(prefix="bcg-", dir=os.environ["RUNNER_TEMP"]))
    bin_dir = install_blood(root)
    restore_archives(root)
    registry, nix = restore_grammars(root)
    with open(os.environ["GITHUB_PATH"], "a", encoding="utf-8") as path:
        print(bin_dir, file=path)
    with open(os.environ["GITHUB_ENV"], "a", encoding="utf-8") as env:
        print(f"BLOODCODEGRAPH_GRAMMAR_REGISTRY={registry.as_posix()}", file=env)
        print(f"BLOODCODEGRAPH_GRAMMAR_NIX={nix.as_posix()}", file=env)


if __name__ == "__main__":
    main()
