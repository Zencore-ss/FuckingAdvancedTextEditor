#!/bin/sh
# Exercise both local build paths without real SVF, compilation or installation.
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d)
trap 'rm -rf -- "$work"' 0
trap 'exit 1' HUP INT TERM
mkdir -p "$work/bin" "$work/checkout/nano/syntax" "$work/checkout/packaging"
cp build.sh VERSION LICENSE fate.1 "$work/checkout/"
cp nano/LICENSE "$work/checkout/nano/"
cp nano/syntax/default.nanorc "$work/checkout/nano/syntax/"
cp packaging/termux.yaml "$work/checkout/packaging/"
export LOG="$work/calls"
export PATH="$work/bin:$PATH"

cat > "$work/bin/svf" <<'EOF'
#!/bin/sh
set -eu
printf 'svf %s\n' "$*" >> "$LOG"
[ "$#" -eq 2 ] && [ "$2" = --yes ] || exit 1
[ "${FAIL_SVF:-}" != "$1" ] || exit 7
case "$1" in
    next)
        if [ "${BUMP_VERSION:-0}" -eq 1 ]; then
            printf '%s\n' 9.8.7 > VERSION
        fi
        ;;
    sync)
        sed -i "s/^  Version:.*/  Version: $(cat VERSION)/" packaging/termux.yaml
        ;;
    *) exit 1 ;;
esac
EOF
cat > "$work/bin/make" <<'EOF'
#!/bin/sh
set -eu
printf 'make %s\n' "$*" >> "$LOG"
printf 'mock make %s\n' "$*"
if [ "${FAIL_MAKE:-0}" -ne 0 ]; then
    echo 'mock make failed' >&2
    exit 8
fi
[ "$PWD" = "$(dirname "$LOG")/checkout" ]
if [ "$*" != install ]; then
    [ "$#" -eq 3 ]
    [ "$1" = -B ] && [ "$2" = fate ]
    [ "$3" = "FATE_SYNTAX_DIR=$PREFIX/share/fate/syntax" ]
fi
touch fate
EOF
cat > "$work/bin/termux-create-package" <<'EOF'
#!/bin/sh
set -eu
printf 'package %s\n' "$*" >> "$LOG"
[ "$#" -eq 1 ] && [ "$1" = packaging/termux.yaml ]
[ "$PWD" = "$(dirname "$LOG")/checkout" ]
[ "${FAIL_PACKAGE:-0}" -eq 0 ] || exit 9
[ "$(awk '/^  Version:/ { print $2 }' "$1")" = "$(cat VERSION)" ]
[ "$(awk '/^  Architecture:/ { print $2 }' "$1")" = aarch64 ]
# The real manifest must refer to files in the checkout, not staged paths.
awk '/^    source:/ { print $2 }' "$1" | while IFS= read -r source; do
    test -e "$source"
done
printf '%s\n' 'mock package' > "fate_$(cat VERSION)_aarch64.deb"
EOF
cat > "$work/bin/dpkg" <<'EOF'
#!/bin/sh
[ "$*" = --print-architecture ] || exit 1
printf 'dpkg %s\n' "$*" >> "$LOG"
echo aarch64
EOF
cat > "$work/bin/apt-get" <<'EOF'
#!/bin/sh
set -eu
printf 'apt-get %s\n' "$*" >> "$LOG"
[ "$#" -eq 4 ]
[ "$1" = install ] && [ "$2" = --reinstall ] && [ "$3" = -y ]
[ "$4" = "./fate_$(cat VERSION)_aarch64.deb" ]
test -f "$4"
[ "${FAIL_APT:-0}" -eq 0 ] || exit 10
EOF
chmod +x "$work/bin/"*
cd "$work/checkout"

export PREFIX=/usr/local
if bash build.sh --package >/dev/null 2>&1; then exit 1; fi
test ! -e "$LOG"
bash build.sh
test "$(cat "$LOG")" = "$(printf 'svf next --yes\nsvf sync --yes\nmake install')"
grep -Fx 'mock make install' build.log
prior_size=$(wc -c < build.log)

export PREFIX=/data/data/com.termux/files/usr
: > "$LOG"
BUMP_VERSION=1 bash build.sh --termux
test "$(cat VERSION)" = 9.8.7
test -f fate_9.8.7_aarch64.deb
test "$(cat "$LOG")" = "$(printf '%s\n' \
    'svf next --yes' \
    'svf sync --yes' \
    "make -B fate FATE_SYNTAX_DIR=$PREFIX/share/fate/syntax" \
    'package packaging/termux.yaml' \
    'dpkg --print-architecture' \
    'apt-get install --reinstall -y ./fate_9.8.7_aarch64.deb')"
test "$(wc -c < build.log)" -gt "$prior_size"
grep -Fx "mock make -B fate FATE_SYNTAX_DIR=$PREFIX/share/fate/syntax" build.log

# Failure at any step stops subsequent operations; unchanged versions succeed.
for step in next sync; do
    : > "$LOG"
    if FAIL_SVF="$step" bash build.sh --termux >/dev/null 2>&1; then exit 1; fi
    if grep -Eq '^(make|package|apt-get) ' "$LOG"; then exit 1; fi
done
: > "$LOG"
if FAIL_MAKE=1 bash build.sh --termux >/dev/null 2>&1; then exit 1; fi
if grep -Eq '^(package|apt-get) ' "$LOG"; then exit 1; fi
grep -Fx 'mock make failed' build.log
: > "$LOG"
if FAIL_PACKAGE=1 bash build.sh --termux >/dev/null 2>&1; then exit 1; fi
if grep -q '^apt-get ' "$LOG"; then exit 1; fi
if FAIL_APT=1 bash build.sh --termux >/dev/null 2>&1; then exit 1; fi
echo "build dispatcher tests passed"
