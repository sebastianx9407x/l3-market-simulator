add_executable(spsc_ring_buffer_test
    spsc_ring_buffer_test.cpp
)

target_link_libraries(spsc_ring_buffer_test
    PRIVATE
    common
    GTest::gtest_main
)

add_executable(shared_memory_manager_test
    shared_memory_manager_test.cpp
)

target_link_libraries(shared_memory_manager_test
    PRIVATE
    common
    GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(spsc_ring_buffer_test)
gtest_discover_tests(shared_memory_manager_test)
