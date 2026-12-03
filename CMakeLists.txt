cmake_minimum_required(VERSION 3.20)
project(UniversalAvatarConverter VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
option(UAC_BUILD_TESTS "Build core tests" ON)
option(UAC_ENABLE_GLTF "Build the glTF 2.0 / GLB importer" ON)
add_library(uac_core
    src/core/AvatarDocument.cpp
    src/core/AvatarValidation.cpp
    src/formats/SlAnimCodec.cpp
    src/formats/SlAnimAdapter.cpp
    src/formats/SlLlmCodec.cpp
    src/formats/SlLlmAdapter.cpp
    src/formats/SlSkeletonProfile.cpp
    src/formats/SlAnimSkeletonBinding.cpp
    src/formats/SlAnimDecodedTracks.cpp
    src/formats/AnimationConversion.cpp
    src/formats/BvhAdapter.cpp
    src/formats/SkeletonMapping.cpp
)
target_include_directories(uac_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
if(UAC_ENABLE_GLTF)
    include(FetchContent)
    FetchContent_Declare(cgltf URL https://github.com/jkuhlmann/cgltf/archive/refs/tags/v1.15.tar.gz)
    FetchContent_GetProperties(cgltf)
    if(NOT cgltf_POPULATED)
        FetchContent_Populate(cgltf)
    endif()
    add_library(uac_cgltf STATIC src/formats/CgltfImplementation.c)
    target_include_directories(uac_cgltf PUBLIC ${cgltf_SOURCE_DIR})
    add_library(uac_gltf src/formats/CgltfAdapter.cpp)
    target_include_directories(uac_gltf PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_link_libraries(uac_gltf PUBLIC uac_core PRIVATE uac_cgltf)
endif()
if(UAC_BUILD_TESTS)
    enable_testing()
    add_executable(uac_core_tests tests/core/AvatarCoreTests.cpp)
    target_compile_definitions(uac_core_tests PRIVATE UAC_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(uac_core_tests PRIVATE uac_core)
    if(UAC_ENABLE_GLTF)
        target_link_libraries(uac_core_tests PRIVATE uac_gltf)
        target_compile_definitions(uac_core_tests PRIVATE UAC_ENABLE_GLTF=1)
    endif()
    add_test(NAME uac_core_tests COMMAND uac_core_tests)
endif()
set(UAC_SL_RESOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/resources/sl")
file(COPY "${UAC_SL_RESOURCE_DIR}" DESTINATION "${CMAKE_CURRENT_BINARY_DIR}/resources")
install(DIRECTORY "${UAC_SL_RESOURCE_DIR}/" DESTINATION "resources/sl")
