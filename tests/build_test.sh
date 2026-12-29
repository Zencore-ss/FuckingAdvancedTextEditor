#!/bin/sh
# Exercise the build dispatcher without installing software or bumping a version.
set -eu
cd "$(dirname "$0")/.."
root=$(pwd -P)
work=$(mktemp -d)
trap 'rm -rf -- "$work"' 0
trap 'exit 1' HUP INT TERM
mkdir -p "$work/bin" "$work/checkout/nano" "$work/checkout/packaging"
cp build.sh VERSION LICENSE "$work/checkout/"
cp nano/LICENSE "$work/checkout/nano/"
cp packaging/termux.yaml "$work/checkout/packaging/"
export LOG="$work/calls"
export TMPDIR="$work"
export PATH="$work/bin:$PATH"

cat > "$work/bin/make" <<'EOF'
#!/bin/sh
set -eu
printf 'make %s\n' "$*" >> "$LOG"
[ "${FAIL_MAKE:-0}" -eq 0 ] || exit 7
prefix=
stage=
for arg do
    case "$arg" in
        PREFIX=*) prefix=${arg#PREFIX=} ;;
        DESTDIR=*) stage=${arg#DESTDIR=} ;;
    esac
done
if [ -n "$stage" ]; then
    mkdir -p "$stage$prefix/bin" "$stage$prefix/share/man/man1" "$stage$prefix/share/fate/syntax"
    touch "$stage$prefix/bin/fate" "$stage$prefix/share/man/man1/fate.1" \
        "$stage$prefix/share/fate/syntax/default.nanorc"
fi
EOF
cat > "$work/bin/dpkg" <<'EOF'
#!/bin/sh
[ "$*" = "--print-architecture" ] || exit 1
echo aarch64
EOF
cat > "$work/bin/termux-create-package" <<'EOF'
#!/bin/sh
set -eu
printf 'package %s\n' "$*" >> "$LOG"
[ "$#" -eq 7 ]
[ "$1" = --prefix ]
[ "$3" = --pkg-version ]
[ "$4" = "$(cat "$(dirname "$LOG")/checkout/VERSION")" ]
[ "$5" = --pkg-arch ]
[ "$6" = aarch64 ]
[ "$7" = "$(dirname "$LOG")/checkout/packaging/termux.yaml" ]
test -f "$7"
test -f bin/fate
test -f share/man/man1/fate.1
test -f share/fate/syntax/default.nanorc
test -f share/doc/fate/LICENSE
test -f share/doc/fate/nano-LICENSE
printf '%s\n' "$PWD" > "$LOG.stage"
printf '%s\n' 'new package' > "fate_${4}_${6}.deb"
[ "${FAIL_PACKAGE:-0}" -eq 0 ] || exit 8
EOF
cat > "$work/bin/svf" <<'EOF'
#!/bin/sh
printf 'svf %s\n' "$*" >> "$LOG"
EOF
chmod +x "$work/bin/"*
cd "$work/checkout"
export PREFIX=/usr/local

bash build.sh --help >/dev/null
if bash build.sh --unknown >/dev/null 2>&1; then exit 1; fi
if bash build.sh --build --install --yes >/dev/null 2>&1; then exit 1; fi
if bash build.sh --build </dev/null >/dev/null 2>&1; then exit 1; fi
if bash build.sh --termux --yes >/dev/null 2>&1; then exit 1; fi
test ! -e "$LOG"
test ! -e build.log

bash build.sh --build --yes
grep -Fx 'make -B PREFIX=/usr/local fate' "$LOG"
grep -Fx '==> done' build.log
prior_size=$(wc -c < build.log)
bash build.sh --install --yes
grep -Fx 'make PREFIX=/usr/local install' "$LOG"
test "$(wc -c < build.log)" -gt "$prior_size"
if FAIL_MAKE=1 bash build.sh --build --yes >/dev/null 2>&1; then exit 1; fi

export PREFIX=/data/data/com.termux/files/usr
deb="fate_$(cat VERSION)_aarch64.deb"
printf '%s\n' 'old package' > "$deb"
if FAIL_PACKAGE=1 bash build.sh --package --yes >/dev/null 2>&1; then exit 1; fi
grep -Fx 'old package' "$deb"
test ! -d "$(cat "$LOG.stage")"
bash build.sh --package --yes
grep -Fx 'new package' "$deb"
test ! -d "$(cat "$LOG.stage")"
if grep -q '^svf ' "$LOG"; then exit 1; fi

bash build.sh --build --bump-version --yes
grep -Fx 'svf next --yes' "$LOG"
echo "build dispatcher tests passed"
