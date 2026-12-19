find_package(PkgConfig REQUIRED)
pkg_check_modules(GTK4 REQUIRED IMPORTED_TARGET gtk4>=4.14 libadwaita-1>=1.5)

add_executable(TicTacToeGtk4
    src/gtkmain.cxx
    src/mainwindow.cxx
    src/boardwidget.cxx)
target_link_libraries(TicTacToeGtk4 PRIVATE PkgConfig::GTK4 TicTacToeCore)
