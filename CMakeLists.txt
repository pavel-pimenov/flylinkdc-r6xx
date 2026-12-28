cmake_minimum_required(VERSION 3.16)
project(FlylinkDC LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BUILD_SHARED_LIBS "Build shared libraries" OFF)
option(FLYLINK_ENABLE_MEDIAINFO "Enable MediaInfoLib" ON)
option(FLYLINK_BUILD_WX_MINIMAL "Build minimal wxWidgets client (macOS/Linux)" OFF)

# Detect target system
if(CMAKE_SYSTEM_NAME STREQUAL "Windows")
    set(IS_WINDOWS TRUE)
else()
    set(IS_WINDOWS FALSE)
endif()

if(CMAKE_CROSSCOMPILING)
    message(STATUS "Cross-compiling for ${CMAKE_SYSTEM_NAME}")
endif()

# ---------------------------------------------------------------------------
# macOS / Linux minimal wxWidgets client (port in progress)
# ---------------------------------------------------------------------------
if(APPLE OR (UNIX AND NOT IS_WINDOWS AND NOT CMAKE_CROSSCOMPILING))
    message(STATUS "FlylinkDC: configuring minimal wxWidgets build for ${CMAKE_SYSTEM_NAME}")

    set(FLYLINK_ENABLE_MEDIAINFO OFF CACHE BOOL "Enable MediaInfoLib" FORCE)

    find_program(WX_CONFIG_EXECUTABLE NAMES wx-config wx-config-3.2
        HINTS
            /opt/local/Library/Frameworks/wxWidgets.framework/Versions/wxWidgets/3.2/bin
            /opt/local/Library/Frameworks/wxWidgets.framework/Versions/wxWidgets/3.1/bin
            /opt/local/libexec/wxWidgets-3.2
            /opt/local/bin
            /usr/bin
    )
    if(NOT WX_CONFIG_EXECUTABLE)
        message(FATAL_ERROR "wx-config not found. macOS (MacPorts): sudo port install wxWidgets-3.2; Linux: install libwxgtk3.2-dev / wxWidgets dev package")
    endif()

    execute_process(COMMAND ${WX_CONFIG_EXECUTABLE} --cxxflags OUTPUT_VARIABLE WX_CXXFLAGS OUTPUT_STRIP_TRAILING_WHITESPACE)
    execute_process(COMMAND ${WX_CONFIG_EXECUTABLE} --libs core,base,aui,adv,net OUTPUT_VARIABLE WX_LIBS OUTPUT_STRIP_TRAILING_WHITESPACE)
    separate_arguments(WX_CXXFLAGS_LIST NATIVE_COMMAND "${WX_CXXFLAGS}")
    string(STRIP "${WX_LIBS}" WX_LIBS)

    # MacPorts boost may be in libexec
    set(_FLY_BOOST_HINTS
        /opt/local/libexec/boost/1.91/include
        /opt/local/libexec/boost/1.87/include
        /opt/local/libexec/boost/1.81/include
        /opt/local/include
    )
    set(_FLY_BOOST_INC "")
    foreach(_p ${_FLY_BOOST_HINTS})
        if(EXISTS "${_p}/boost/config.hpp")
            set(_FLY_BOOST_INC "${_p}")
            break()
        endif()
    endforeach()

    include_directories(
        ${CMAKE_CURRENT_SOURCE_DIR}/client
        ${CMAKE_CURRENT_SOURCE_DIR}/sockpp/include
        /opt/local/include
        ${_FLY_BOOST_INC}
    )
    link_directories(/opt/local/lib /opt/local/libexec/boost/1.91/lib)

    add_definitions(
        -DUNICODE
        -D_UNICODE
        -DTORRENT_NO_DEPRECATE
        -DFLYLINKDC_USE_SOCKPP
        -DFLYLINKDC_NO_MEDIAINFO
    )
    if(APPLE)
        add_definitions(-DFLYLINKDC_MACOS)
    endif()
    if(UNIX)
        add_definitions(-DFLYLINKDC_POSIX)
    endif()

    # sockpp (static)
    set(SOCKPP_BUILD_SHARED OFF CACHE BOOL "" FORCE)
    set(SOCKPP_BUILD_STATIC ON CACHE BOOL "" FORCE)
    set(SOCKPP_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(SOCKPP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(SOCKPP_BUILD_DOCUMENTATION OFF CACHE BOOL "" FORCE)
    add_subdirectory(sockpp EXCLUDE_FROM_ALL)

    # libtorrent-rasterbar (optional, from system/MacPorts)
    find_package(PkgConfig QUIET)
    set(FLYLINK_HAVE_LIBTORRENT OFF)
    if(PKG_CONFIG_FOUND)
        pkg_check_modules(LIBTORRENT_RB QUIET libtorrent-rasterbar)
    endif()
    if(LIBTORRENT_RB_FOUND)
        set(FLYLINK_HAVE_LIBTORRENT ON)
        message(STATUS "libtorrent-rasterbar: ${LIBTORRENT_RB_VERSION} (pkg-config)")
    else()
        find_library(LIBTORRENT_RB_LIBRARY NAMES torrent-rasterbar PATHS /opt/local/lib /usr/lib /usr/local/lib)
        find_path(LIBTORRENT_RB_INCLUDE_DIR NAMES libtorrent/session.hpp PATHS /opt/local/include /usr/include /usr/local/include)
        if(LIBTORRENT_RB_LIBRARY AND LIBTORRENT_RB_INCLUDE_DIR)
            set(FLYLINK_HAVE_LIBTORRENT ON)
            set(LIBTORRENT_RB_LIBRARIES ${LIBTORRENT_RB_LIBRARY})
            set(LIBTORRENT_RB_INCLUDE_DIRS ${LIBTORRENT_RB_INCLUDE_DIR})
            message(STATUS "libtorrent-rasterbar: ${LIBTORRENT_RB_LIBRARY}")
        endif()
    endif()

    # Minimal standalone smoke target (always buildable with wxWidgets only)
    add_executable(flylinkdc_wx_mac_smoke windows/wxMacSmoke.cpp)
    target_compile_options(flylinkdc_wx_mac_smoke PRIVATE ${WX_CXXFLAGS_LIST})
    if(WX_LIBS)
        target_link_options(flylinkdc_wx_mac_smoke PRIVATE "SHELL:${WX_LIBS}")
    endif()

    # Minimal cross-platform client (hub chat via sockpp + torrent via libtorrent)
    add_executable(flylinkdc_mini windows/wxMiniMain.cpp)
    target_compile_options(flylinkdc_mini PRIVATE ${WX_CXXFLAGS_LIST})
    if(WX_LIBS)
        target_link_options(flylinkdc_mini PRIVATE "SHELL:${WX_LIBS}")
    endif()
    target_include_directories(flylinkdc_mini PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/sockpp/include)
    target_link_libraries(flylinkdc_mini PRIVATE sockpp-static)
    if(FLYLINK_HAVE_LIBTORRENT)
        target_compile_definitions(flylinkdc_mini PRIVATE FLYLINKDC_WITH_LIBTORRENT)
        target_include_directories(flylinkdc_mini PRIVATE ${LIBTORRENT_RB_INCLUDE_DIRS})
        if(LIBTORRENT_RB_CFLAGS_OTHER)
            target_compile_options(flylinkdc_mini PRIVATE ${LIBTORRENT_RB_CFLAGS_OTHER})
        endif()
        target_link_libraries(flylinkdc_mini PRIVATE ${LIBTORRENT_RB_LIBRARIES})
        if(LIBTORRENT_RB_LIBRARY_DIRS)
            target_link_directories(flylinkdc_mini PRIVATE ${LIBTORRENT_RB_LIBRARY_DIRS})
        endif()
    else()
        message(WARNING "libtorrent-rasterbar not found; flylinkdc_mini will build without torrent support. MacPorts: sudo port install libtorrent-rasterbar boost191 openssl3")
    endif()

    message(STATUS "wx-config: ${WX_CONFIG_EXECUTABLE}")
    message(STATUS "MediaInfo: OFF (macOS/Linux minimal build)")
    message(STATUS "sockpp: static (vendored)")
    message(STATUS "libtorrent: ${FLYLINK_HAVE_LIBTORRENT}")

    # Full core library + wxWidgets client with core (OpenSSL 3, vendored deps).
    option(FLYLINK_BUILD_CORE_WX "Build core library and full wxWidgets client with core" ON)
    if(FLYLINK_BUILD_CORE_WX)
        include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/FlylinkPosixCore.cmake)

        execute_process(
            COMMAND ${WX_CONFIG_EXECUTABLE} --libs core,base,aui,adv,net,xml,richtext,html
            OUTPUT_VARIABLE FLY_WX_CORE_LIBS
            OUTPUT_STRIP_TRAILING_WHITESPACE
        )

        set(FLY_WX_INCLUDE_DIRS "")
        set(FLY_WX_COMPILE_OPTS "")
        foreach(_flag ${WX_CXXFLAGS_LIST})
            if(_flag MATCHES "^-I(.+)$")
                list(APPEND FLY_WX_INCLUDE_DIRS "${CMAKE_MATCH_1}")
            elseif(_flag MATCHES "^-D")
                # UNICODE/_UNICODE and feature flags are set on the target.
                if(NOT _flag MATCHES "^-D(UNICODE|_UNICODE)$")
                    list(APPEND FLY_WX_COMPILE_OPTS "${_flag}")
                endif()
            else()
                list(APPEND FLY_WX_COMPILE_OPTS "${_flag}")
            endif()
        endforeach()

        add_executable(flylinkdc_wx_core ${FLYLINK_WX_CORE_SOURCES})
        target_include_directories(flylinkdc_wx_core BEFORE PRIVATE
            ${FLY_POSIX_ROOT}/client
            ${CMAKE_CURRENT_SOURCE_DIR}/windows
            ${FLY_WX_INCLUDE_DIRS}
        )
        target_compile_definitions(flylinkdc_wx_core PRIVATE FLYLINKDC_USE_WX FLYLINKDC_WITH_CORE)
        target_compile_options(flylinkdc_wx_core PRIVATE ${FLY_WX_COMPILE_OPTS})
        target_link_libraries(flylinkdc_wx_core PRIVATE flylinkdc_core)
        if(FLY_WX_CORE_LIBS)
            target_link_options(flylinkdc_wx_core PRIVATE "SHELL:${FLY_WX_CORE_LIBS}")
        endif()
    endif()

    return()
endif()

# ---------------------------------------------------------------------------
# Windows / existing build (kept as-is)
# ---------------------------------------------------------------------------

# Include directories
include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/boost
    ${CMAKE_CURRENT_SOURCE_DIR}/openssl/include
    ${CMAKE_CURRENT_SOURCE_DIR}/wtl
    ${CMAKE_CURRENT_SOURCE_DIR}/zlib-ng
    ${CMAKE_CURRENT_SOURCE_DIR}/windows
    ${CMAKE_CURRENT_SOURCE_DIR}/bzip2
    ${CMAKE_CURRENT_SOURCE_DIR}/leveldb/include
    ${CMAKE_CURRENT_SOURCE_DIR}/client
    ${CMAKE_CURRENT_SOURCE_DIR}/libtorrent/include
    ${CMAKE_CURRENT_SOURCE_DIR}/selene/include
    ${CMAKE_CURRENT_SOURCE_DIR}/lua
    ${CMAKE_CURRENT_SOURCE_DIR}/jsoncpp/include
    ${CMAKE_CURRENT_SOURCE_DIR}/maxminddb
    ${CMAKE_CURRENT_SOURCE_DIR}/mediainfolib/Source
    ${CMAKE_CURRENT_SOURCE_DIR}/Zenlib/Source
)

# Preprocessor definitions
add_definitions(
    -DUNICODE
    -D_UNICODE
    -DBOOST_USE_WINDOWS_H
    -DTORRENT_NO_DEPRECATE
    -DWEBRTC_WIN
    -DZMQ_STATIC
    -DOS_WIN
    -DLEVELDB_PLATFORM_WINDOWS
    -DOPENSSL_SYSNAME_WIN32
    -DHAVE_NATUPNP_H
)

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_definitions(-D_DEBUG)
else()
    add_definitions(-DNDEBUG)
endif()

# Compiler-specific flags
if(MSVC)
    add_compile_options(/W4 /wd4996)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wno-deprecated-declarations)
endif()

# Find libraries (for cross-compilation, we assume they are installed in the sysroot)
find_library(ZLIB_LIBRARY NAMES zlib1 zlib PATHS /usr/x86_64-w64-mingw32/lib)
find_library(BZIP2_LIBRARY NAMES bz2 PATHS /usr/x86_64-w64-mingw32/lib)
find_library(OPENSSL_SSL_LIBRARY NAMES ssl PATHS /usr/x86_64-w64-mingw32/lib)
find_library(OPENSSL_CRYPTO_LIBRARY NAMES crypto PATHS /usr/x86_64-w64-mingw32/lib)
find_library(LIBTORRENT_LIBRARY NAMES torrent PATHS /usr/x86_64-w64-mingw32/lib)
find_library(LEVELDB_LIBRARY NAMES leveldb PATHS /usr/x86_64-w64-mingw32/lib)
find_library(LUA_LIBRARY NAMES lua5.3 lua PATHS /usr/x86_64-w64-mingw32/lib)
find_library(JSONCPP_LIBRARY NAMES jsoncpp PATHS /usr/x86_64-w64-mingw32/lib)
find_library(MAXMINDDB_LIBRARY NAMES maxminddb PATHS /usr/x86_64-w64-mingw32/lib)
find_library(MEDIAINFO_LIBRARY NAMES mediainfo PATHS /usr/x86_64-w64-mingw32/lib)
find_library(ZEN_LIBRARY NAMES zen PATHS /usr/x86_64-w64-mingw32/lib)

# Client library
file(GLOB_RECURSE CLIENT_SOURCES
    client/*.cpp
    client/*.c
    client/webrtc/rtc_base/synchronization/*.cc
    client/webrtc/talk/base/*.cc
    client/XMLParser/*.cpp
    client/sqlite/*.c
    client/sqlite/*.cpp
    client/idna/*.cpp
    client/FlyFeatures/*.cpp
)

# Exclude StringDefs.cpp because it's generated
list(FILTER CLIENT_SOURCES EXCLUDE REGEX ".*StringDefs\\.cpp$")

add_library(client STATIC ${CLIENT_SOURCES})
target_link_libraries(client
    ${ZLIB_LIBRARY}
    ${BZIP2_LIBRARY}
    ${OPENSSL_SSL_LIBRARY}
    ${OPENSSL_CRYPTO_LIBRARY}
    ${LIBTORRENT_LIBRARY}
    ${LEVELDB_LIBRARY}
    ${LUA_LIBRARY}
    ${JSONCPP_LIBRARY}
    ${MAXMINDDB_LIBRARY}
    ${MEDIAINFO_LIBRARY}
    ${ZEN_LIBRARY}
)

# Windows GUI executable
file(GLOB_RECURSE WINDOWS_SOURCES
    windows/*.cpp
    windows/*.c
)

# Resource files
if(IS_WINDOWS)
    set(RESOURCE_FILES
        FlylinkDC.rc
        FlylinkDC_version.rc
    )
    list(APPEND WINDOWS_SOURCES ${RESOURCE_FILES})
endif()

add_executable(flylinkdc ${WINDOWS_SOURCES})
target_link_libraries(flylinkdc
    client
    # Windows libraries
    ws2_32 winmm powrprof gdiplus delayimp msimg32 wininet shell32 comdlg32 uxtheme
    imagehlp shfolder
)

install(TARGETS flylinkdc DESTINATION bin)
