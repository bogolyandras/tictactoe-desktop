#!/usr/bin/env bash
# Build a source RPM from a git ref, then rebuild it in a clean container per distro.
#
#   packaging/rpm/build.sh                 # SRPM + all targets
#   packaging/rpm/build.sh srpm            # SRPM only
#   packaging/rpm/build.sh fedora el10     # SRPM + the named targets
#
# Environment:
#   REF=<git ref>       what to archive (default HEAD; uncommitted changes are NOT included)
#   ENGINE=podman|docker  container engine (default: podman, else docker)
#
# Output: dist/rpm/{*.tar.gz,*.src.rpm} and dist/rpm/<target>/*.rpm
set -euo pipefail

root=$(git -C "$(dirname "${BASH_SOURCE[0]}")" rev-parse --show-toplevel)
spec=$root/packaging/rpm/tictactoe-desktop.spec
out=$root/dist/rpm
ref=${REF:-HEAD}

declare -A IMAGE=(
    [fedora]=registry.fedoraproject.org/fedora:latest
    [el10]=quay.io/almalinuxorg/almalinux:10
    [tumbleweed]=registry.opensuse.org/opensuse/tumbleweed:latest
    [leap16]=registry.opensuse.org/opensuse/leap:16.0
)
ALL_TARGETS=(fedora el10 tumbleweed leap16)

engine=${ENGINE:-}
if [[ -z $engine ]]; then
    if command -v podman >/dev/null; then engine=podman; else engine=docker; fi
fi

name=$(rpmspec -q --qf '%{name}\n' --srpm "$spec" 2>/dev/null | head -n1 || true)
name=${name:-tictactoe-desktop}
version=$(awk '/^Version:/ {print $2; exit}' "$spec")
cmake_version=$(sed -nE 's/^project *\(.*VERSION ([0-9.]+).*/\1/p' "$root/CMakeLists.txt" | head -n1)
if [[ -n $cmake_version && $cmake_version != "$version" ]]; then
    echo "warning: spec Version $version differs from CMake project version $cmake_version" >&2
fi

targets=()
want_srpm_only=0
for arg in "$@"; do
    if [[ $arg == srpm ]]; then want_srpm_only=1
    elif [[ -v IMAGE[$arg] ]]; then targets+=("$arg")
    else echo "unknown target: $arg (known: srpm ${ALL_TARGETS[*]})" >&2; exit 2
    fi
done
if [[ $# -eq 0 ]]; then targets=("${ALL_TARGETS[@]}"); fi

# --- source tarball and SRPM -------------------------------------------------
mkdir -p "$out"
tarball=$out/$name-$version.tar.gz
git -C "$root" archive --format=tar.gz --prefix="$name-$version/" -o "$tarball" "$ref"

top=$out/rpmbuild
rm -rf "$top"
rpmbuild -bs "$spec" \
    --define "_topdir $top" \
    --define "_sourcedir $out" \
    --define "_srcrpmdir $out" >/dev/null
rm -rf "$top"
srpm=$(ls -t "$out"/*.src.rpm | head -n1)
echo "SRPM: $srpm"

if [[ $want_srpm_only -eq 1 || ${#targets[@]} -eq 0 ]]; then exit 0; fi

# --- per-distro rebuild in a container ---------------------------------------
# Runs inside the container. The spec is re-evaluated there, so the distro
# conditionals and BuildRequires are the target's own, not this host's.
inner='
set -euo pipefail
top=/root/build
if command -v dnf >/dev/null; then
    dnf -y install rpm-build
    install_deps() { dnf -y --enablerepo=crb install "$@" 2>/dev/null || dnf -y install "$@"; }
else
    zypper -n install rpm-build
    install_deps() { zypper -n install "$@"; }
fi
rpm -i --define "_topdir $top" /in/*.src.rpm
specfile=$(ls "$top"/SPECS/*.spec)
install_deps $(rpmspec -q --buildrequires "$specfile" | awk "{print \$1}" | sort -u)
rpmbuild -ba --define "_topdir $top" "$specfile"
cp "$top"/RPMS/*/*.rpm /out/
'

failed=()
for t in "${targets[@]}"; do
    echo "=== $t (${IMAGE[$t]}) ==="
    rm -rf "${out:?}/$t"
    mkdir -p "$out/$t"
    if "$engine" run --rm \
            -v "$srpm:/in/$(basename "$srpm"):ro,Z" \
            -v "$out/$t:/out:Z" \
            "${IMAGE[$t]}" bash -c "$inner" >"$out/$t/build.log" 2>&1; then
        echo "ok:     $(ls "$out/$t" | grep -c '\.rpm$') rpm(s) in dist/rpm/$t"
    else
        echo "FAILED: see dist/rpm/$t/build.log"
        failed+=("$t")
    fi
done

if [[ ${#failed[@]} -gt 0 ]]; then
    echo "failed targets: ${failed[*]}" >&2
    exit 1
fi
