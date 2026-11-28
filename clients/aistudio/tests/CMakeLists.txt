find_package(GTest REQUIRED)
include(GoogleTest)

add_executable(aistudio-client-tests aistudio_test.cpp)
target_link_libraries(aistudio-client-tests PRIVATE Cutefish::AIStudioClient GTest::gtest_main)
gtest_discover_tests(aistudio-client-tests PROPERTIES RESOURCE_LOCK aistudio-session-bus)
