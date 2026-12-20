find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets LinguistTools)

qt_standard_project_setup(I18N_TRANSLATED_LANGUAGES hu)

qt_add_executable(TicTacToeQt WIN32
    src/main.cxx
    src/mainwindow.cxx
    src/boardwidget.cxx
    src/startpage.cxx
    src/boardpainter.cxx)
target_link_libraries(TicTacToeQt PRIVATE Qt6::Widgets TicTacToeCore)
set_target_properties(TicTacToeQt PROPERTIES OUTPUT_NAME tictactoe-qt)

qt_add_resources(TicTacToeQt icons
    PREFIX /icons
    BASE data
    FILES data/com.bogolyandras.tictactoe.qt.svg)

# Strings: `cmake --build build --target update_translations` refreshes translations/*.ts,
# the .qm files are built and embedded into the executable.
qt_add_translations(TicTacToeQt
    TS_FILE_BASE tictactoe
    TS_FILE_DIR translations
    SOURCES src/mainwindow.cxx src/boardwidget.cxx src/startpage.cxx)

include(GNUInstallDirs)
set(APP_ID com.bogolyandras.tictactoe.qt)
install(TARGETS TicTacToeQt RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
if (UNIX AND NOT APPLE)
    install(FILES data/${APP_ID}.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    install(FILES data/${APP_ID}.metainfo.xml DESTINATION ${CMAKE_INSTALL_DATADIR}/metainfo)
    install(FILES data/${APP_ID}.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
endif ()
