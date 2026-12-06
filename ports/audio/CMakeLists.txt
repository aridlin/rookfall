cmake_minimum_required(VERSION 3.16)
project(RookfallAudio LANGUAGES C)

include(FetchContent)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(BUILD_SHARED_LIBS OFF)
set(BUILD_TESTING OFF)
set(INSTALL_DOCS OFF)
set(OPUS_DISABLE_INTRINSICS ON)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Os -ffunction-sections -fdata-sections)
endif()

set(opus_url "https://downloads.xiph.org/releases/opus/opus-1.5.2.tar.gz")
set(ogg_url "https://downloads.xiph.org/releases/ogg/libogg-1.3.5.tar.gz")
set(opusfile_url "https://downloads.xiph.org/releases/opus/opusfile-0.12.tar.gz")
if(DEFINED ENV{ROOK_AUDIO_ARCHIVES} AND NOT "$ENV{ROOK_AUDIO_ARCHIVES}" STREQUAL "")
    set(opus_url "$ENV{ROOK_AUDIO_ARCHIVES}/opus-1.5.2.tar.gz")
    set(ogg_url "$ENV{ROOK_AUDIO_ARCHIVES}/libogg-1.3.5.tar.gz")
    set(opusfile_url "$ENV{ROOK_AUDIO_ARCHIVES}/opusfile-0.12.tar.gz")
endif()
FetchContent_Declare(ogg URL "${ogg_url}"
    URL_HASH SHA256=0eb4b4b9420a0f51db142ba3f9c64b333f826532dc0f48c6410ae51f4799b664)
FetchContent_Declare(opus URL "${opus_url}"
    URL_HASH SHA256=65c1d2f78b9f2fb20082c38cbe47c951ad5839345876e46941612ee87f9a7ce1)
FetchContent_Declare(opusfile_source URL "${opusfile_url}"
    URL_HASH SHA256=118d8601c12dd6a44f52423e68ca9083cc9f2bfe72da7a8c1acb22a80ae3550b)
FetchContent_MakeAvailable(ogg opus opusfile_source)

# Only the decoder portion of opusfile is used. Network inputs and TLS are unnecessary.
add_library(rook_opusfile STATIC
    "${opusfile_source_SOURCE_DIR}/src/info.c"
    "${opusfile_source_SOURCE_DIR}/src/internal.c"
    "${opusfile_source_SOURCE_DIR}/src/opusfile.c"
    "${opusfile_source_SOURCE_DIR}/src/stream.c")
target_include_directories(rook_opusfile PUBLIC "${opusfile_source_SOURCE_DIR}/include")
target_compile_definitions(rook_opusfile PRIVATE OP_HAVE_LRINTF)
target_link_libraries(rook_opusfile PUBLIC ogg opus m)

# The shell build entry points link these same static libraries.
install(TARGETS rook_opusfile ogg opus ARCHIVE DESTINATION lib COMPONENT rook-audio)
install(FILES "${opusfile_source_SOURCE_DIR}/include/opusfile.h"
    "${opus_SOURCE_DIR}/include/opus_multistream.h" "${opus_SOURCE_DIR}/include/opus.h"
    "${opus_SOURCE_DIR}/include/opus_types.h" "${opus_SOURCE_DIR}/include/opus_defines.h"
    DESTINATION include COMPONENT rook-audio)
install(FILES "${ogg_SOURCE_DIR}/include/ogg/ogg.h" "${ogg_SOURCE_DIR}/include/ogg/os_types.h"
    "${ogg_BINARY_DIR}/include/ogg/config_types.h" DESTINATION include/ogg COMPONENT rook-audio)
