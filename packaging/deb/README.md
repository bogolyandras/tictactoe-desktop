# Debian / Ubuntu packages

`build.sh` archives a git ref as the upstream tarball, adds `debian/`, and builds
in a clean container per target, so each build uses that distro's own libraries.

```
packaging/deb/build.sh              # all targets
packaging/deb/build.sh debian13     # one target
REF=v0.1.0 packaging/deb/build.sh   # a tag instead of HEAD
```

Needs `git` and `podman` (or `ENGINE=docker`). Uncommitted changes are not
included, because the tarball comes from `git archive`. `debian/` itself is read
from the working tree.

| Target | Image |
|---|---|
| `debian13` | `debian:13` |
| `ubuntu2604` | `ubuntu:26.04` |

Output: `dist/deb/<target>/` with `tictactoe-gtk_*.deb`, `tictactoe-qt_*.deb`,
the `.dsc`, `.changes` and `build.log`.

Ubuntu 24.04 and Debian 12 are not supported: their cmake is older than the 3.31
the project requires, and Ubuntu 24.04 has Qt 6.4. Use Flatpak there.

## Releasing

1. Commit your changes.
2. Add an entry to `debian/changelog` (version `X.Y.Z-1`) and keep it in step with
   the CMake `project(VERSION)` and the RPM spec. `build.sh` warns on a mismatch.
3. Run `build.sh`.

The maintainer address in `debian/control` and `debian/changelog` is a
placeholder (`noreply@example.invalid`). Set a real one before publishing.
