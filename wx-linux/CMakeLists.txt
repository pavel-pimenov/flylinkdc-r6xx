cmake_minimum_required(VERSION 3.16)
project(flylinkdc_wx LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Threads REQUIRED)
find_package(OpenSSL REQUIRED)
find_package(wxWidgets 3.2 REQUIRED COMPONENTS core base aui adv richtext net xml)
include(${wxWidgets_USE_FILE})

set(ROOT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/..")
set(WX_UI_DIR "${ROOT_DIR}/windows")
set(HTTPLIB_DIR "${ROOT_DIR}/httplib")

# Cross-platform HTTP client (cpp-httplib 0.72.0 + FlylinkDC adapter)
add_library(flyhttp STATIC
    "${HTTPLIB_DIR}/httplib.cc"
    "${ROOT_DIR}/client/FlyHttp.cpp"
)
target_include_directories(flyhttp PUBLIC "${HTTPLIB_DIR}" "${ROOT_DIR}/client")
target_compile_definitions(flyhttp PUBLIC CPPHTTPLIB_OPENSSL_SUPPORT FLYLINKDC_USE_HTTPLIB)
target_link_libraries(flyhttp PUBLIC OpenSSL::SSL OpenSSL::Crypto Threads::Threads)

add_executable(flyhttp_test "${CMAKE_CURRENT_SOURCE_DIR}/flyhttp_test.cpp")
target_link_libraries(flyhttp_test PRIVATE flyhttp)

# Linux wx UI shell (core-linked Windows project is not part of this target)
file(GLOB WX_UI_SOURCES "${WX_UI_DIR}/wx*.cpp")
# Core-linked entry point and Win32/GUI global stubs are Windows/MSVC-only.
list(FILTER WX_UI_SOURCES EXCLUDE REGEX "wxFlylinkAppCore\\.cpp$")
list(FILTER WX_UI_SOURCES EXCLUDE REGEX "wxCoreBridgeStubs\\.cpp$")

add_executable(flylinkdc_wx ${WX_UI_SOURCES})
target_include_directories(flylinkdc_wx PRIVATE "${WX_UI_DIR}" "${ROOT_DIR}/client")
target_compile_definitions(flylinkdc_wx PRIVATE FLYLINKDC_USE_WX)
# Experimental link with core (will expose unresolved symbols from excluded files).
target_link_libraries(flylinkdc_wx PRIVATE flylinkdc_core ${wxWidgets_LIBRARIES})

# Experimental: Linux core library (POSIX-port in progress).
# Syntax-probe PASS subset (76/82 client/*.cpp); excludes known Win32-heavy blockers.
file(GLOB CLIENT_CORE_SOURCES "${ROOT_DIR}/client/*.cpp")
set(CLIENT_CORE_EXCLUDE
    "${ROOT_DIR}/client/Util.cpp"
    "${ROOT_DIR}/client/ShareManager.cpp"
    "${ROOT_DIR}/client/CFlylinkDBManager.cpp"
    "${ROOT_DIR}/client/FlyHttp.cpp"
)
list(REMOVE_ITEM CLIENT_CORE_SOURCES ${CLIENT_CORE_EXCLUDE})
# sqlite amalgamation (C) is needed by DB code when compiled in.
list(APPEND CLIENT_CORE_SOURCES "${ROOT_DIR}/client/sqlite/sqlite3.c")

add_library(flylinkdc_core STATIC ${CLIENT_CORE_SOURCES})
target_include_directories(flylinkdc_core PUBLIC
    ${ROOT_DIR}
    ${ROOT_DIR}/client
    ${ROOT_DIR}/boost
    ${ROOT_DIR}/leveldb/include
    ${ROOT_DIR}/leveldb
    ${ROOT_DIR}/jsoncpp/include
    ${ROOT_DIR}/selene/include
    ${ROOT_DIR}/openssl/include
    ${ROOT_DIR}/zlib-ng
    ${ROOT_DIR}/bzip2
    ${ROOT_DIR}/libtorrent/include
    ${ROOT_DIR}/MediaInfoLib/Source
    ${ROOT_DIR}/ZenLib/Source
    ${ROOT_DIR}/maxminddb
    ${ROOT_DIR}/lua
)
target_compile_definitions(flylinkdc_core PUBLIC
    NDEBUG UNICODE _UNICODE
    FLYLINKDC_USE_HTTPLIB
    FLYLINKDC_USE_LASTIP_AND_USER_RATIO
    FLYLINKDC_USE_SQLITE
    FLYLINKDC_USE_EXT_JSON
    RIP_USE_CONNECTION_AUTODETECT
    FLYLINKDC_USE_DOS_GUARD
    _GNU_SOURCE
)
target_link_libraries(flylinkdc_core PUBLIC flyhttp OpenSSL::SSL OpenSSL::Crypto Threads::Threads)
