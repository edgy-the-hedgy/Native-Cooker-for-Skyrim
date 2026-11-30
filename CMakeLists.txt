cmake_minimum_required(VERSION 3.25)
project(NativeCooker VERSION 0.3.0 LANGUAGES CXX)

if(NOT WIN32 OR NOT MSVC)
    message(FATAL_ERROR "The initial Native Cooker CLI requires Windows and MSVC.")
endif()

find_package(nlohmann_json 3.12 CONFIG REQUIRED)
add_executable(native-cooker
    src/main.cpp
    src/dds_inventory.cpp
    src/nif_inventory.cpp
    src/pg_resolver.cpp
    src/source_digest.cpp)
target_compile_features(native-cooker PRIVATE cxx_std_23)
target_compile_definitions(native-cooker PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(native-cooker PRIVATE /W4 /permissive- /utf-8)
target_link_libraries(native-cooker PRIVATE nlohmann_json::nlohmann_json bcrypt)
