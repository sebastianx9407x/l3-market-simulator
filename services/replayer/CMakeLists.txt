add_executable(replayer
    src/main.cpp
)

target_include_directories(replayer
    PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(replayer PRIVATE cxx_std_23)