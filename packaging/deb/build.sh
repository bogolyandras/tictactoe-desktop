#!/usr/bin/env bash
# Build .deb packages from a git ref in clean Debian/Ubuntu containers.
#
#   packaging/deb/build.sh                  # all targets
#   packaging/deb/build.sh debian13         # the named targets
#
# Environment:
#   REF=<git ref>         what to archive (default HEAD; uncommitted changes are NOT included)
#   ENGINE=podman|docker  container engine (default: podman, else docker)
#
# Output: dist/deb/<target>/*.deb (plus .dsc, .changes and the orig tarball)
set -euo pipefail

root=$(git -C "$(dirname "${BASH_SOURCE[0]}")" rev-parse --show-toplevel)
debian=$root/packaging/deb/debian
out=$root/dist/deb
ref=${REF:-HEAD}

declare -A IMAGE=(
    [debian13]=docker.io/library/debian:13
    [ubuntu2604]=docker.io/library/ubuntu:26.04
)
ALL_TARGETS=(debian13 ubuntu2604)

engine=${ENGINE:-}
if [[ -z $engine ]]; then
    if command -v podman >/dev/null; then engine=podman; else engine=docker; fi
fi

name=$(sed -n '1s/ .*//p' "$debian/changelog")
full=$(sed -nE '1s/^[^(]*\(([^)]*)\).*/\1/p' "$debian/changelog")   # 0.1.0-1
version=${full%-*}                                                    # 0.1.0
cmake_version=$(sed -nE 's/^project *\(.*VERSION ([0-9.]+).*/\1/p' "$root/CMakeLists.txt" | head -n1)
if [[ -n $cmake_version && $cmake_version != "$version" ]]; then
    echo "warning: debian/changelog version $version differs from CMake project version $cmake_version" >&2
fi

targets=()
for arg in "$@"; do
    if [[ -v IMAGE[$arg] ]]; then targets+=("$arg")
    else echo "unknown target: $arg (known: ${ALL_TARGETS[*]})" >&2; exit 2
    fi
done
if [[ $# -eq 0 ]]; then targets=("${ALL_TARGETS[@]}"); fi

# --- upstream tarball (the .orig.tar.gz of the Debian source package) ---------
mkdir -p "$out"
orig=$out/${name}_$version.orig.tar.gz
git -C "$root" archive --format=tar.gz --prefix="$name-$version/" -o "$orig" "$ref"
echo "orig: $orig"

# Runs inside the container: unpack, add debian/, install the target's own
# build dependencies, build.
inner='
set -euo pipefail
export DEBIAN_FRONTEND=noninteractive
apt-get update -qq
apt-get install -y -qq dpkg-dev debhelper devscripts equivs >/dev/null
mkdir /work && cd /work
cp /in/*.orig.tar.gz .
tar xf *.orig.tar.gz
cd */
cp -r /debian debian
mk-build-deps -i -r -t "apt-get -y -qq --no-install-recommends" debian/control >/dev/null
dpkg-buildpackage -us -uc
cd ..
cp *.deb *.dsc *.changes *.debian.tar.* /out/
'

failed=()
for t in "${targets[@]}"; do
    echo "=== $t (${IMAGE[$t]}) ==="
    rm -rf "${out:?}/$t"
    mkdir -p "$out/$t"
    if "$engine" run --rm \
            -v "$orig:/in/$(basename "$orig"):ro,Z" \
            -v "$debian:/debian:ro,Z" \
            -v "$out/$t:/out:Z" \
            "${IMAGE[$t]}" bash -c "$inner" >"$out/$t/build.log" 2>&1; then
        echo "ok:     $(ls "$out/$t" | grep -c '\.deb$') deb(s) in dist/deb/$t"
    else
        echo "FAILED: see dist/deb/$t/build.log"
        failed+=("$t")
    fi
done

if [[ ${#failed[@]} -gt 0 ]]; then
    echo "failed targets: ${failed[*]}" >&2
    exit 1
fi
