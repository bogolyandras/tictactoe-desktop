# Add source to this project's executable.
add_executable (TicTacToeWin32 WIN32 "src/winmain.cxx" "src/mainwindowlogic.cxx" "src/startscreen.cxx" "src/D2BrushToolkit.cpp" "resource/resource.rc")
target_link_libraries(TicTacToeWin32 PUBLIC ComCtl32.lib d2d1.lib TicTacToeCore)

add_compile_definitions(UNICODE _UNICODE WIN32_LEAN_AND_MEAN)

if(MINGW)
    target_compile_options(TicTacToeWin32 PRIVATE -municode)
    target_link_options(TicTacToeWin32 PRIVATE -municode)
endif()
