# RPM packaging

One spec (`tictactoe-desktop.spec`) builds a source RPM that is rebuilt per
distro in a clean container. Binary packages: `tictactoe-gtk` and
`tictactoe-qt`.

## Requirements on the host

- `git`, `rpmbuild` (package `rpm-build`) to make the SRPM
- `podman` (or `docker`, with `ENGINE=docker`) to rebuild it per distro

## Build

```
packaging/rpm/build.sh                 # SRPM + all targets
packaging/rpm/build.sh srpm            # SRPM only
packaging/rpm/build.sh fedora el10     # SRPM + selected targets
```

Targets: `fedora`, `el10` (AlmaLinux 10), `tumbleweed`, `leap16`. Output goes to `dist/rpm/` (git-ignored):

- `tictactoe-desktop-<version>.tar.gz` and `.src.rpm`
- `<target>/*.rpm` and `<target>/build.log`

The first run pulls the container images; builds take a few minutes each.

## Notes

- The tarball is made with `git archive` of `REF` (default `HEAD`), so
  **commit your changes first**; uncommitted files are not included.
  `REF=v0.1.0 packaging/rpm/build.sh` builds a tag.
- To release: bump `Version:` in the spec (and the CMake project version,
  the script warns if they differ) and add a `%changelog` entry.
- Each build also produces `-debuginfo` and `-debugsource` RPMs; ignore them.

## Supported distros

Both frontends are built everywhere. EL9 and Leap 15.6 are not supported:
their gtk4/libadwaita, cmake and gcc are too old (the GTK4 code needs gtk4 >=
4.14 and libadwaita >= 1.5, the project needs cmake 3.31 and C++23). Use the
Flatpak there.

The spec evaluates its `%if` conditions and `BuildRequires` inside each
container, so distro differences belong in the spec, not in the script.

## Testing a built package

```
podman run --rm -it -v $PWD/dist/rpm/fedora:/rpms:Z registry.fedoraproject.org/fedora:latest \
    sh -c 'dnf -y install /rpms/tictactoe-qt-*.x86_64.rpm && rpm -ql tictactoe-qt'
```

## Flatpak

Separate manifests live in `packaging/flatpak/`. They don't use the SRPM.
