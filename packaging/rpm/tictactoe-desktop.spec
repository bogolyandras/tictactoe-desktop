# Source RPM for Fedora, CentOS Stream / EL, and openSUSE.
# Build with packaging/rpm/build.sh; the frontends are separate binary packages.
#
# Needs gtk4 >= 4.14, libadwaita >= 1.5, Qt 6.5 and a C++23 compiler, so EL9
# and Leap 15.6 are not supported.
# Either frontend can be dropped with: rpmbuild --without gtk / --without qt

%bcond_without gtk
%bcond_without qt

Name:           tictactoe-desktop
Version:        0.1.0
Release:        1%{?dist}
Summary:        Five-in-a-row against a computer opponent
License:        MIT
URL:            https://github.com/bogolyandras/tictactoe-desktop
Source0:        %{name}-%{version}.tar.gz

BuildRequires:  cmake >= 3.31
BuildRequires:  make
BuildRequires:  gcc-c++
BuildRequires:  desktop-file-utils
%if 0%{?fedora}
BuildRequires:  appstream
%endif
%if %{with gtk}
BuildRequires:  pkgconfig(gtk4) >= 4.14
BuildRequires:  pkgconfig(libadwaita-1) >= 1.5
%endif
%if %{with qt}
BuildRequires:  cmake(Qt6Widgets) >= 6.5
BuildRequires:  cmake(Qt6LinguistTools)
%endif

%description
Tic-Tac-Toe in the gomoku style: get three, four or five marks in a row on a
configurable board, playing against a heuristic computer opponent.

This is the source package; install the frontend you want.

%if %{with gtk}
%package -n tictactoe-gtk
Summary:        Five-in-a-row against a computer opponent (GTK4 + libadwaita)
Requires:       hicolor-icon-theme

%description -n tictactoe-gtk
Tic-Tac-Toe in the gomoku style: get three, four or five marks in a row on a
configurable board, playing against a heuristic computer opponent.

This is the GTK 4 and libadwaita frontend.
%endif

%if %{with qt}
%package -n tictactoe-qt
Summary:        Five-in-a-row against a computer opponent (Qt 6)
Requires:       hicolor-icon-theme

%description -n tictactoe-qt
Tic-Tac-Toe in the gomoku style: get three, four or five marks in a row on a
configurable board, playing against a heuristic computer opponent.

This is the Qt 6 frontend, with Hungarian translation.
%endif

%prep
%autosetup -n %{name}-%{version}

%build
%cmake \
    -DCMAKE_BUILD_TYPE=Release \
    -DBUILD_GTK4=%{?with_gtk:ON}%{!?with_gtk:OFF} \
    -DBUILD_QT6=%{?with_qt:ON}%{!?with_qt:OFF}
%cmake_build

%install
%cmake_install

%check
find %{buildroot}%{_datadir}/applications -name '*.desktop' -exec desktop-file-validate {} +
%if 0%{?fedora}
find %{buildroot}%{_datadir}/metainfo -name '*.metainfo.xml' -exec appstreamcli validate --no-net {} +
%endif

%if %{with gtk}
%files -n tictactoe-gtk
%license LICENSE
%{_bindir}/tictactoe-gtk
%{_datadir}/applications/com.bogolyandras.tictactoe.gtk.desktop
%{_datadir}/metainfo/com.bogolyandras.tictactoe.gtk.metainfo.xml
%{_datadir}/icons/hicolor/scalable/apps/com.bogolyandras.tictactoe.gtk.svg
%endif

%if %{with qt}
%files -n tictactoe-qt
%license LICENSE
%{_bindir}/tictactoe-qt
%{_datadir}/applications/com.bogolyandras.tictactoe.qt.desktop
%{_datadir}/metainfo/com.bogolyandras.tictactoe.qt.metainfo.xml
%{_datadir}/icons/hicolor/scalable/apps/com.bogolyandras.tictactoe.qt.svg
%endif

%changelog
* Sun Dec 20 2026 András Bögöly -0.1.0-1
- Initial package
