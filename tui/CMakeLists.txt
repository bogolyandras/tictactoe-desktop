# Terminal frontend: the same code on Windows (10 and later) and POSIX terminals. Everything
# but the two terminal_*.cxx / entry_*.cxx files is platform independent; the real terminal is
# behind the abstract Terminal class (src/terminal.h) so tests can use a fake one.
add_library(TicTacToeTuiLib STATIC
        "src/bufferedterminal.cxx"
        "src/inputparser.cxx"
        "src/screen.cxx"
        "src/theme.cxx"
        "src/tuiapp.cxx"
        "src/tuimain.cxx")
target_include_directories(TicTacToeTuiLib PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(TicTacToeTuiLib PUBLIC TicTacToeCore)
# std::getenv for COLORFGBG; MSVC calls it unsafe
target_compile_definitions(TicTacToeTuiLib PRIVATE _CRT_SECURE_NO_WARNINGS)

if (WIN32)
    target_sources(TicTacToeTuiLib PRIVATE "src/terminal_win32.cxx")
    set(TUI_ENTRY "src/entry_win32.cxx")
else ()
    target_sources(TicTacToeTuiLib PRIVATE "src/terminal_posix.cxx")
    set(TUI_ENTRY "src/entry_posix.cxx")
endif ()

add_executable(TicTacToeTui "${TUI_ENTRY}")
target_link_libraries(TicTacToeTui PRIVATE TicTacToeTuiLib)
set_target_properties(TicTacToeTui PROPERTIES OUTPUT_NAME tictactoe-tui)

# wmain needs -municode with MinGW (MSVC picks it up by itself). The exe should also start from a
# plain terminal, where the toolchain's DLLs are not on PATH: the compiler runtime is linked
# statically, and the one DLL that cannot be (winpthread) is copied next to the exe.
if (MINGW)
    target_link_options(TicTacToeTui PRIVATE -municode -static-libgcc -static-libstdc++)
    get_filename_component(MINGW_BIN_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)
    if (EXISTS "${MINGW_BIN_DIR}/libwinpthread-1.dll")
        add_custom_command(TARGET TicTacToeTui POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different "${MINGW_BIN_DIR}/libwinpthread-1.dll" "$<TARGET_FILE_DIR:TicTacToeTui>")
    endif ()
endif ()

if (BUILD_TESTING_CORE)
    add_executable(TicTacToeTuiTest "tests/tuitest.cxx")
    target_link_libraries(TicTacToeTuiTest PRIVATE TicTacToeTuiLib)
    add_test(NAME tui COMMAND TicTacToeTuiTest)
endif ()
