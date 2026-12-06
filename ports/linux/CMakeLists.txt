cmake_minimum_required(VERSION 3.16)
project(RookfallStandalone LANGUAGES CXX ASM)

find_package(SDL2 CONFIG REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(GLES REQUIRED IMPORTED_TARGET glesv2)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(repo "${CMAKE_CURRENT_SOURCE_DIR}/../..")
add_subdirectory("../audio" "audio")
set(notices "${CMAKE_CURRENT_BINARY_DIR}/third_party_notices.hpp")
add_custom_command(OUTPUT "${notices}"
    COMMAND Python3::Interpreter "${repo}/tools/embed-notices.py" "${notices}"
    DEPENDS "${repo}/tools/embed-notices.py" "${repo}/public/CREDITS.txt"
            "${repo}/FONT-LICENSE.txt" "${repo}/include/glm/LICENSE"
            "${repo}/third_party/SDL2-LICENSE.txt" "${repo}/ports/android/AndroidManifest.xml"
            "${repo}/third_party/minimp3-LICENSE.txt" "${repo}/third_party/stb_vorbis-LICENSE.txt"
            "${repo}/third_party/Opus-LICENSE.txt" "${repo}/third_party/opusfile-LICENSE.txt"
            "${repo}/third_party/libogg-LICENSE.txt"
    VERBATIM)
set(soundtrack "${CMAKE_CURRENT_BINARY_DIR}/soundtrack.S")
file(GLOB tracks "${repo}/public/music-*.ogg")
add_custom_command(OUTPUT "${soundtrack}"
    COMMAND Python3::Interpreter "${repo}/tools/embed-soundtrack.py" "${soundtrack}"
    DEPENDS "${repo}/tools/embed-soundtrack.py" ${tracks}
    VERBATIM)
add_executable(Rookfall-Linux-x64 "${repo}/src/app.cpp" "${notices}" "${soundtrack}")
set_target_properties(Rookfall-Linux-x64 PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS OFF)
target_compile_definitions(Rookfall-Linux-x64 PRIVATE ROOK_EMBED_NOTICES)
target_include_directories(Rookfall-Linux-x64 PRIVATE "${repo}/include"
    "${CMAKE_CURRENT_BINARY_DIR}" "${ROOK_SDL_PREFIX}/include")
target_compile_options(Rookfall-Linux-x64 PRIVATE -O2)
target_link_options(Rookfall-Linux-x64 PRIVATE -static-libstdc++ -static-libgcc -Wl,--gc-sections -s)
target_link_libraries(Rookfall-Linux-x64 PRIVATE SDL2::SDL2-static PkgConfig::GLES rook_opusfile)
