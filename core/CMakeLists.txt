# Add source to this project's executable.
add_library (TicTacToeCore STATIC
        "src/errors.cxx"
        "src/winlines.cxx"
        "src/board.cxx"
        "src/gridgeometry.cxx"
        "src/ai/heuristicai.cxx"
        "src/gamemodel.cxx")

# Export the headers so consumers (win32, gtk4) get them just by linking against this target.
target_include_directories(TicTacToeCore PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")

# TODO: Add tests and install targets if needed.
