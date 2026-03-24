cmake_minimum_required(VERSION 3.24)
project(l3_market_simulator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

add_compile_options(-Wall -Wextra -Wpedantic -Werror)

# --- Sanitizers (Debug only) ---
option(ENABLE_ASAN  "Enable AddressSanitizer + UndefinedBehaviorSanitizer" ON)
option(ENABLE_TSAN  "Enable ThreadSanitizer (mutually exclusive with ASan)" OFF)

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    if(ENABLE_TSAN)
        message(STATUS "ThreadSanitizer enabled")
        add_compile_options(-fsanitize=thread -fno-omit-frame-pointer)
        add_link_options(-fsanitize=thread)
    elseif(ENABLE_ASAN)
        message(STATUS "AddressSanitizer + UBSan enabled")
        add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
        add_link_options(-fsanitize=address,undefined)
    endif()
endif()

add_subdirectory(common)
add_subdirectory(services/replayer)

# --- Testing ---
enable_testing()
include(FetchContent)
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.15.2
)
FetchContent_MakeAvailable(googletest)

add_subdirectory(common/tests)
