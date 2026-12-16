#!/usr/bin/env bash
# Installs the toolchain and Renode on Ubuntu 24.04.
#   ./scripts/setup_ubuntu.sh
set -euo pipefail

RENODE_VERSION=1.17.1

echo "==> Installing toolchain packages"
sudo apt-get update
sudo apt-get install -y \
    gcc-arm-none-eabi libnewlib-arm-none-eabi \
    gdb-multiarch cmake ninja-build git wget

if ! command -v renode >/dev/null 2>&1; then
    echo "==> Installing Renode ${RENODE_VERSION}"
    tmp=$(mktemp -d)
    wget -q -O "$tmp/renode.deb" \
        "https://github.com/renode/renode/releases/download/v${RENODE_VERSION}/renode_${RENODE_VERSION}_amd64.deb"
    sudo apt-get install -y "$tmp/renode.deb"
    rm -rf "$tmp"
fi

echo
arm-none-eabi-gcc --version | head -1
cmake --version | head -1
renode --version | head -1
echo "==> Done. Next: cmake --preset debug && cmake --build --preset debug"
