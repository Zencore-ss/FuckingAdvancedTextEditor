#!/usr/bin/env bash
# Build, install, or package FATE from the current checkout (no clone or pull).
set -euo pipefail

usage() {
    cat <<'EOF'
Usage: ./build.sh [--build | --install | --termux | --package] [--yes]
  --build         Rebuild the editor for use from this checkout.
  --install       Build and install directly under PREFIX (default /usr/local).
  --termux        Build a native Termux .deb and install it with APT.
  --package       Build a native package without installing it (currently Termux).
  --yes           Authorize the selected action without prompting.
  -h, --help      Show this help.

Every authorized build runs svf next and svf sync before compiling.
Without an action, an interactive menu offers the supported actions.
EOF
}

fail() {
    echo "ERROR: $*" >&2
    exit 1
}

action=
yes=0
install_package=0
while [ "$#" -gt 0 ]; do
    case "$1" in
        --build|--install|--termux|--package)
            [ -z "$action" ] || fail "Choose only one build action."
            action=$1
            ;;
        --yes) yes=1 ;;
        --bump-version) ;; # Compatibility: versioning now always runs.
        -h|--help) usage; exit 0 ;;
        *) usage >&2; fail "Unknown argument: $1" ;;
    esac
    shift
done

cd "$(dirname "$0")"
repo=$(pwd -P)
prefix=${PREFIX:-/usr/local}
termux=0
case "$prefix" in
    /data/data/*/files/usr|/data/user/0/*/files/usr) termux=1 ;;
esac

if [ -z "$action" ]; then
    if [ ! -t 0 ]; then
        usage >&2
        fail "Specify an action for non-interactive use."
    fi
    printf 'Build FATE [b], install directly [i]'
    if [ "$termux" -eq 1 ]; then
        printf ', build and install a Termux .deb [p]'
    fi
    printf ', or quit [q]: '
    read -r choice || exit 1
    case "$choice" in
        b|B) action=--build ;;
        i|I) action=--install ;;
        p|P) [ "$termux" -eq 1 ] || fail "No package backend for this environment."; action=--termux ;;
        q|Q|'') exit 0 ;;
        *) fail "Unknown action: $choice" ;;
    esac
fi

case "$action" in
    --package|--termux)
        [ "$termux" -eq 1 ] || fail "Native Termux packaging requires a Termux PREFIX."
        if [ "$action" = --termux ]; then
            install_package=1
            command -v apt-get >/dev/null 2>&1 || fail "apt-get is required."
        fi
        action=--termux
        command -v termux-create-package >/dev/null 2>&1 ||
            fail "termux-create-package is required."
        command -v dpkg >/dev/null 2>&1 || fail "dpkg is required."
        arch=$(dpkg --print-architecture)
        case "$arch" in
            aarch64|arm|i686|x86_64) ;;
            *) fail "Unsupported Termux architecture: $arch" ;;
        esac
        if [ "$install_package" -eq 1 ]; then
            echo "==> Build a Termux $arch .deb in $repo and install it with APT."
        else
            echo "==> Build a Termux $arch .deb in $repo (no installation)."
        fi
        ;;
    --build) echo "==> Rebuild $repo/fate for use from this checkout." ;;
    --install) echo "==> Build and install FATE under $prefix." ;;
esac
command -v make >/dev/null 2>&1 || fail "make is required."
command -v svf >/dev/null 2>&1 || fail "svf is required for every build."
echo "==> Run svf next and svf sync before building."
if [ "$yes" -ne 1 ]; then
    [ -t 0 ] || fail "Use --yes to authorize writes non-interactively."
    printf 'Proceed? [y/N] '
    read -r answer || exit 1
    case "$answer" in y|Y|yes|YES) ;; *) echo "Cancelled."; exit 0 ;; esac
fi

# Keep the approved build output visible and append it to the checkout log.
run_build() {
    echo "==> svf next --yes"
    svf next --yes
    echo "==> svf sync --yes"
    svf sync --yes

    case "$action" in
        --build)
            make -B PREFIX="$prefix" fate
            ;;
        --install)
            make PREFIX="$prefix" install
            ;;
        --termux)
            version=$(cat VERSION)
            case "$version" in
                ''|*[!a-zA-Z0-9.+~:-]*) fail "Invalid package version in VERSION." ;;
            esac

            # Stage exactly the normal installation layout without writing to PREFIX.
            stage=$(mktemp -d "${TMPDIR:-$prefix/tmp}/fate-package.XXXXXX")
            trap 'rm -rf -- "$stage"' 0
            trap 'exit 1' HUP INT TERM
            make PREFIX="$prefix" BINDIR="$prefix/bin" MANDIR="$prefix/share/man" \
                DESTDIR="$stage" install
            install -d "$stage$prefix/share/doc/fate"
            install -m 644 LICENSE "$stage$prefix/share/doc/fate/LICENSE"
            install -m 644 nano/LICENSE "$stage$prefix/share/doc/fate/nano-LICENSE"

            deb="fate_${version}_${arch}.deb"
            # Avoid broken CLI file/directory overrides in termux-create-package.
            # Relative manifest sources and the default .deb output use this cwd.
            (
                cd "$stage$prefix"
                termux-create-package --prefix "$prefix" --pkg-version "$version" \
                    --pkg-arch "$arch" "$repo/packaging/termux.yaml"
            )
            [ -f "$stage$prefix/$deb" ] || fail "Expected package was not created: $deb"
            mv -fT -- "$stage$prefix/$deb" "$repo/$deb"
            echo "==> Package built: $repo/$deb"
            if [ "$install_package" -eq 1 ]; then
                echo "==> Installing $deb with APT"
                if [ "$yes" -eq 1 ]; then
                    apt-get install --reinstall -y "$repo/$deb"
                else
                    apt-get install --reinstall "$repo/$deb"
                fi
                dpkg -S "$prefix/bin/fate"
            else
                echo "    Install with: apt install ./$deb"
            fi
            ;;
    esac
    echo "==> done"
}
run_build 2>&1 | tee -a "$repo/build.log"
