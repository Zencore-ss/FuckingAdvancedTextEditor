#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")"

case "$#:${1:-}" in
    0:|1:--termux) ;;
    *) echo "Usage: $0 [--termux]" >&2; exit 2 ;;
esac

{
    svf next --yes
    svf sync --yes

    if [[ "${1:-}" == "--termux" ]]; then
        make -B fate FATE_SYNTAX_DIR="$PREFIX/share/fate/syntax"
        termux-create-package packaging/termux.yaml
        apt-get install --reinstall -y "./fate_$(cat VERSION)_$(dpkg --print-architecture).deb"
    else
        make install
    fi
} 2>&1 | tee -a build.log
