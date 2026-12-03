cmake_minimum_required(VERSION 3.20)
project(UniversalAvatarConverter VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(UAC_BUILD_TESTS "Build core tests" ON)

add_library(uac_core
    src/core/AvatarDocument.cpp
    src/core/AvatarValidation.cpp
)
target_include_directories(uac_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

if(UAC_BUILD_TESTS)
    enable_testing()
    add_executable(uac_core_tests tests/core/AvatarCoreTests.cpp)
    target_link_libraries(uac_core_tests PRIVATE uac_core)
    add_test(NAME uac_core_tests COMMAND uac_core_tests)
endif()
