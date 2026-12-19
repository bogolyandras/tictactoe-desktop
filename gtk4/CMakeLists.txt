find_package(PkgConfig REQUIRED)
pkg_check_modules(GTK4 REQUIRED IMPORTED_TARGET gtk4>=4.14 libadwaita-1>=1.5)

add_executable(TicTacToeGtk4
    src/gtkmain.cxx
    src/mainwindow.cxx
    src/boardwidget.cxx)
target_link_libraries(TicTacToeGtk4 PRIVATE PkgConfig::GTK4 TicTacToeCore)
set_target_properties(TicTacToeGtk4 PROPERTIES OUTPUT_NAME tictactoe-gtk)

include(GNUInstallDirs)
set(APP_ID com.bogolyandras.tictactoe.gtk)
install(TARGETS TicTacToeGtk4 RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES data/${APP_ID}.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES data/${APP_ID}.metainfo.xml DESTINATION ${CMAKE_INSTALL_DATADIR}/metainfo)
install(FILES data/${APP_ID}.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
