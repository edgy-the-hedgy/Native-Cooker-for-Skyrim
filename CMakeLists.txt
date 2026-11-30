cmake_minimum_required(VERSION 3.25)
project(NativeCooker VERSION 0.4.0 LANGUAGES CXX)

if(NOT WIN32 OR NOT MSVC)
    message(FATAL_ERROR "Native Cooker currently requires Windows and MSVC.")
endif()

option(NATIVE_COOKER_BUILD_CLI "Build standalone Native Cooker CLI" ${PROJECT_IS_TOP_LEVEL})
find_package(nlohmann_json 3.12 CONFIG REQUIRED)
add_library(NativeCookerCore STATIC
    src/core/asset_path.cpp
    src/core/dds_inventory.cpp
    src/core/nif_inventory.cpp
    src/core/pg_resolver.cpp
    src/core/source_digest.cpp)
add_library(NativeCooker::Core ALIAS NativeCookerCore)
target_include_directories(NativeCookerCore PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_features(NativeCookerCore PUBLIC cxx_std_23)
target_compile_definitions(NativeCookerCore PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(NativeCookerCore PRIVATE /W4 /permissive- /utf-8)
target_link_libraries(NativeCookerCore PRIVATE nlohmann_json::nlohmann_json bcrypt)

if(NATIVE_COOKER_BUILD_CLI)
    add_executable(native-cooker src/cli/main.cpp src/cli/loose_asset_provider.cpp)
    target_compile_definitions(native-cooker PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
    target_compile_options(native-cooker PRIVATE /W4 /permissive- /utf-8)
    target_link_libraries(native-cooker PRIVATE NativeCooker::Core)
endif()
