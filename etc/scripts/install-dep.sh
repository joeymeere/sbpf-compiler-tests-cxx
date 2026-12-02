#!/bin/sh
set -eu

package=$1
machine="$(uname -s)/$(uname -m)"
dest=build/deps/$package

case "$package" in
    mollusk)
        case "$machine" in
            Darwin/arm64) host=darwin-arm64 ;;
            Darwin/x86_64) host=darwin-x64 ;;
            Linux/aarch64 | Linux/arm64) host=linux-arm64 ;;
            Linux/x86_64) host=linux-x64 ;;
            *) echo "No prebuilt Mollusk release for this host. Set MOLLUSK_DIR." >&2; exit 1 ;;
        esac
        archive=mollusk-cxx-v0.1.0-$host.tar.gz
        release=https://github.com/joeymeere/mollusk-cxx/releases/download/v0.1.0
        strip=1
        files='include/mollusk.h lib/libmollusk.a'
        ;;
    sbpf-linker)
        case "$machine" in
            Darwin/arm64) host=aarch64-apple-darwin ;;
            Darwin/x86_64) host=x86_64-apple-darwin ;;
            Linux/aarch64 | Linux/arm64) host=aarch64-unknown-linux-musl ;;
            Linux/x86_64) host=x86_64-unknown-linux-musl ;;
            Linux/riscv64) host=riscv64gc-unknown-linux-musl ;;
            *) echo "No prebuilt sbpf-linker release for this host. Set SBPF_LINKER." >&2; exit 1 ;;
        esac
        archive=sbpf-linker-$host.tar.gz
        release=https://github.com/blueshift-gg/sbpf-linker/releases/download/v0.2.8
        strip=0
        files=sbpf-linker
        ;;
    *) echo "Unknown dependency: $package" >&2; exit 1 ;;
esac

ready() {
    for file in $files; do
        test -f "$1/$file" || return 1
    done
}

if ready "$dest"; then
    echo "$package is already installed in $dest"
    exit 0
fi
if [ -e "$dest" ] || [ -L "$dest" ]; then
    echo "Incomplete $package installation at $dest. Move it aside and retry." >&2
    exit 1
fi

mkdir -p build/deps
stage=$(mktemp -d "build/deps/.$package.XXXXXX")
trap 'rm -r "$stage"' 0
curl -fsSL --retry 3 "$release/$archive" -o "$stage/$archive"
curl -fsSL --retry 3 "$release/SHA256SUMS" -o "$stage/SHA256SUMS"
(
    cd "$stage"
    awk -v archive="$archive" '$2 == archive { print; found = 1 } END { exit !found }' SHA256SUMS > SHA256SUM
    if command -v sha256sum >/dev/null 2>&1; then
        sha256sum -c SHA256SUM
    else
        LC_ALL=C shasum -a 256 -c SHA256SUM
    fi
    mkdir extracted
    LC_ALL=C tar -xzf "$archive" -C extracted --strip-components "$strip"
    ready extracted
)

lock=$dest.lock
mkdir "$lock"
trap 'rm -r "$stage"; rmdir "$lock"' 0
if [ ! -e "$dest" ] && [ ! -L "$dest" ]; then
    mv "$stage/extracted" "$dest"
fi
echo "$package is installed in $dest"
