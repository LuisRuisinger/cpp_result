# ==================================================================================================
# A separate project that consumes the library as a user would: through FetchContent if
# FETCHCONTENT_SOURCE_DIR_CPP_RESULT names a source tree, from an installed package otherwise.
# ==================================================================================================

cmake_minimum_required(VERSION 3.23)
project(cpp_result_package_test LANGUAGES CXX)

if (FETCHCONTENT_SOURCE_DIR_CPP_RESULT)
    include(FetchContent)
    FetchContent_Declare(cpp_result)
    FetchContent_MakeAvailable(cpp_result)
else ()
    find_package(cpp_result REQUIRED)
endif ()

add_executable(consumer main.cpp)
target_link_libraries(consumer PRIVATE cpp::result)

enable_testing()
add_test(NAME consumer COMMAND consumer)
