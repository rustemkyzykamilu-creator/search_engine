cmake_minimum_required(VERSION 3.14)
project(search_engine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

include(FetchContent)

FetchContent_Declare(
    json
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
)
FetchContent_MakeAvailable(json)

FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/609281088cfefc76f9d0ce82e1ff6c30cc3591e5.zip
)
include_directories(${gtest_SOURCE_DIR}/include ${gtest_SOURCE_DIR})
if(MINGW)
    set(gtest_disable_pthreads on)
endif()
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

find_package(Threads REQUIRED)

add_library(search_engine_lib STATIC
    src/converter_json.cpp
    src/inverted_index.cpp
    src/search_server.cpp
)
target_include_directories(search_engine_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(search_engine_lib PUBLIC nlohmann_json::nlohmann_json Threads::Threads)

add_executable(search_engine src/main.cpp)
target_link_libraries(search_engine PRIVATE search_engine_lib)

add_custom_command(TARGET search_engine POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_CURRENT_SOURCE_DIR}/config.json
        ${CMAKE_CURRENT_SOURCE_DIR}/requests.json
        $<TARGET_FILE_DIR:search_engine>
)

enable_testing()

add_executable(search_engine_tests
    tests/test_inverted_index.cpp
    tests/test_search_server.cpp
    tests/test_converter_json.cpp
)
target_link_libraries(search_engine_tests PRIVATE search_engine_lib gtest_main)

include(GoogleTest)
gtest_discover_tests(search_engine_tests)
