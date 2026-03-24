add_executable(replayer
    src/main.cpp
    src/itch_parser.cpp
    src/replayer.cpp
)

target_include_directories(replayer
    PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(replayer
    PRIVATE
    common
)
