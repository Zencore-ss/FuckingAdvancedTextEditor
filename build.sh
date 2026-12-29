#!/usr/bin/env bash
# build.sh - version, build, and install fate from the current checkout.
# Assumes the repository is already fresh and up to date: no clone, no pull.
#
# 1. If SemVer Forge (svf) is on PATH, bump the version with `svf next --yes`.
# 2. Build with make.
# 3. On success, install natively with `make install` (PREFIX, default
#    /usr/local, is honored from the environment).

set -uo pipefail
build_dir=$(dirname "$0") || exit 1

(
main() {
	cd "$build_dir" || exit 1

	if command -v svf >/dev/null 2>&1; then
	    echo "==> svf next --yes"
	    if ! svf next --yes; then
	        echo "warning: svf next failed; building without a version bump" >&2
	    fi
	else
	    echo "==> svf not found; skipping version bump" >&2
	    echo "   SemVer Forge: https://github.com/Zencore-ss/semver-forge" >&2
	fi

	echo "==> make install"
	if [ -n "${PREFIX:-}" ]; then
	    make PREFIX="$PREFIX" install || exit 1
	else
	    make install || exit 1
	fi

	echo "==> done: fate installed${PREFIX:+ to $PREFIX}"
}
main
) 2>&1 | tee -a "$build_dir/build.log"
