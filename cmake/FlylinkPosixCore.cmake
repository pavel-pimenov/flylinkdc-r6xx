# Cross-platform POSIX core library (macOS and Linux) with OpenSSL 3.
# Included from root CMakeLists.txt and wx-linux/CMakeLists.txt.

if(TARGET flylinkdc_core)
    return()
endif()

get_filename_component(FLY_POSIX_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)

find_package(Threads REQUIRED)

# MacPorts installs OpenSSL 3 into its own prefix; make it discoverable by default.
if(APPLE AND NOT OPENSSL_ROOT_DIR AND EXISTS "/opt/local/libexec/openssl3")
    set(OPENSSL_ROOT_DIR "/opt/local/libexec/openssl3")
endif()
find_package(OpenSSL 3 REQUIRED)

# Vendored Boost (1.93) must take precedence over any system Boost in /opt/local/include.
include_directories(BEFORE "${FLY_POSIX_ROOT}/boost")

# --- Vendored zlib-ng (native zng_* API, without ZLIB_COMPAT) ---
file(GLOB FLY_ZLIB_NG_SOURCES "${FLY_POSIX_ROOT}/zlib-ng/*.c")
list(FILTER FLY_ZLIB_NG_SOURCES EXCLUDE REGEX "cpu_features\\.c$")
file(GLOB FLY_ZLIB_NG_GENERIC_SOURCES "${FLY_POSIX_ROOT}/zlib-ng/arch/generic/*.c")
list(APPEND FLY_ZLIB_NG_SOURCES ${FLY_ZLIB_NG_GENERIC_SOURCES})
add_library(flylinkdc_zlib STATIC ${FLY_ZLIB_NG_SOURCES})
target_include_directories(flylinkdc_zlib PUBLIC "${FLY_POSIX_ROOT}/zlib-ng")
target_compile_definitions(flylinkdc_zlib PRIVATE DISABLE_RUNTIME_CPU_DETECTION PUBLIC WITH_GZFILEOP)
set_target_properties(flylinkdc_zlib PROPERTIES POSITION_INDEPENDENT_CODE ON)

# --- Vendored bzip2 ---
file(GLOB FLY_BZIP2_SOURCES "${FLY_POSIX_ROOT}/bzip2/*.c")
add_library(flylinkdc_bzip2 STATIC ${FLY_BZIP2_SOURCES})
target_include_directories(flylinkdc_bzip2 PUBLIC "${FLY_POSIX_ROOT}/bzip2")
set_target_properties(flylinkdc_bzip2 PROPERTIES POSITION_INDEPENDENT_CODE ON)

# --- Vendored leveldb (POSIX port, header-only port_stdcxx) ---
file(GLOB FLY_LEVELDB_SOURCES
    "${FLY_POSIX_ROOT}/leveldb/db/*.cc"
    "${FLY_POSIX_ROOT}/leveldb/table/*.cc"
    "${FLY_POSIX_ROOT}/leveldb/util/*.cc"
    "${FLY_POSIX_ROOT}/leveldb/helpers/memenv/memenv.cc"
)
list(FILTER FLY_LEVELDB_SOURCES EXCLUDE REGEX "env_windows\\.cc$")
list(FILTER FLY_LEVELDB_SOURCES EXCLUDE REGEX "_test\\.cc$")
add_library(flylinkdc_leveldb STATIC ${FLY_LEVELDB_SOURCES})
target_include_directories(flylinkdc_leveldb BEFORE
    PUBLIC "${FLY_POSIX_ROOT}/leveldb/include"
    PRIVATE "${FLY_POSIX_ROOT}/leveldb"
)
target_compile_definitions(flylinkdc_leveldb PUBLIC LEVELDB_PLATFORM_POSIX)
set_target_properties(flylinkdc_leveldb PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_link_libraries(flylinkdc_leveldb PUBLIC Threads::Threads)

# --- Vendored Lua 5.5 (matches selene.h headers used by flyServer) ---
file(GLOB FLY_LUA_SOURCES "${FLY_POSIX_ROOT}/lua/*.c")
add_library(flylinkdc_lua STATIC ${FLY_LUA_SOURCES})
target_include_directories(flylinkdc_lua PUBLIC "${FLY_POSIX_ROOT}/lua")
target_compile_definitions(flylinkdc_lua PRIVATE LUA_USE_POSIX LUA_USE_DLOPEN)
set_target_properties(flylinkdc_lua PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_link_libraries(flylinkdc_lua PUBLIC ${CMAKE_DL_LIBS})

# --- Vendored libtorrent 2.1.3 (static, OpenSSL 3, vendored Boost 1.93) ---
file(GLOB_RECURSE FLY_LIBTORRENT_SOURCES CONFIGURE_DEPENDS "${FLY_POSIX_ROOT}/libtorrent/src/*.cpp")
list(FILTER FLY_LIBTORRENT_SOURCES EXCLUDE REGEX "libtorrent_pch\\.cpp$")
add_library(flylinkdc_libtorrent STATIC ${FLY_LIBTORRENT_SOURCES})
target_include_directories(flylinkdc_libtorrent BEFORE
    PUBLIC
        "${FLY_POSIX_ROOT}/libtorrent/include"
        "${FLY_POSIX_ROOT}/boost"
    PRIVATE
        "${FLY_POSIX_ROOT}/libtorrent/deps/try_signal"
)
target_compile_definitions(flylinkdc_libtorrent
    PUBLIC
        TORRENT_ABI_VERSION=2
        TORRENT_USE_OPENSSL
        TORRENT_USE_LIBCRYPTO
        BOOST_ASIO_NO_DEPRECATED
        BOOST_SYSTEM_USE_UTF8
        BOOST_ALL_NO_LIB
    PRIVATE
        BOOST_ASIO_HEADER_ONLY
)
set_target_properties(flylinkdc_libtorrent PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_link_libraries(flylinkdc_libtorrent PUBLIC
    OpenSSL::SSL
    OpenSSL::Crypto
    Threads::Threads
    ${CMAKE_DL_LIBS}
)
if(APPLE)
    target_link_libraries(flylinkdc_libtorrent PUBLIC
        "-framework CoreFoundation"
        "-framework SystemConfiguration"
    )
endif()

# --- Vendored Boost.Thread (matches vendored Boost 1.93 headers) ---
file(GLOB FLY_BOOST_THREAD_SOURCES
    "${FLY_POSIX_ROOT}/boost/libs/thread/src/pthread/*.cpp"
)
list(APPEND FLY_BOOST_THREAD_SOURCES "${FLY_POSIX_ROOT}/boost/libs/thread/src/future.cpp")
add_library(flylinkdc_boost_thread STATIC ${FLY_BOOST_THREAD_SOURCES})
target_include_directories(flylinkdc_boost_thread BEFORE PUBLIC "${FLY_POSIX_ROOT}/boost")
target_compile_definitions(flylinkdc_boost_thread PUBLIC BOOST_ALL_NO_LIB BOOST_THREAD_NO_LIB)
set_target_properties(flylinkdc_boost_thread PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_link_libraries(flylinkdc_boost_thread PUBLIC Threads::Threads)

# --- Cross-platform HTTP client (cpp-httplib + FlylinkDC adapter) ---
add_library(flyhttp STATIC
    "${FLY_POSIX_ROOT}/httplib/httplib.cc"
    "${FLY_POSIX_ROOT}/client/FlyHttp.cpp"
)
target_include_directories(flyhttp PUBLIC
    "${FLY_POSIX_ROOT}/httplib"
    "${FLY_POSIX_ROOT}/client"
)
target_compile_definitions(flyhttp PUBLIC CPPHTTPLIB_OPENSSL_SUPPORT FLYLINKDC_USE_HTTPLIB)
target_link_libraries(flyhttp PUBLIC OpenSSL::SSL OpenSSL::Crypto Threads::Threads)
if(APPLE)
    # cpp-httplib uses Security.framework for macOS TLS trust settings.
    target_link_libraries(flyhttp PUBLIC "-framework Security")
endif()
set_target_properties(flyhttp PROPERTIES POSITION_INDEPENDENT_CODE ON)

# --- FlylinkDC core library ---
file(GLOB CLIENT_CORE_SOURCES "${FLY_POSIX_ROOT}/client/*.cpp")
# FlyHttp.cpp is already part of flyhttp (avoids duplicate symbols and keeps httplib flags isolated).
list(REMOVE_ITEM CLIENT_CORE_SOURCES "${FLY_POSIX_ROOT}/client/FlyHttp.cpp")

list(APPEND CLIENT_CORE_SOURCES
    "${FLY_POSIX_ROOT}/client/XMLParser/xmlParser.cpp"
    "${FLY_POSIX_ROOT}/client/sqlite/sqlite3.c"
    "${FLY_POSIX_ROOT}/client/sqlite/sqlite3x_command.cpp"
    "${FLY_POSIX_ROOT}/client/sqlite/sqlite3x_connection.cpp"
    "${FLY_POSIX_ROOT}/client/sqlite/sqlite3x_reader.cpp"
    "${FLY_POSIX_ROOT}/client/sqlite/sqlite3x_transaction.cpp"
    "${FLY_POSIX_ROOT}/client/idna/punycode.cpp"
    "${FLY_POSIX_ROOT}/client/idna/idna_posix.cpp"
    "${FLY_POSIX_ROOT}/client/webrtc/rtc_base/synchronization/rw_lock_wrapper.cc"
    "${FLY_POSIX_ROOT}/client/webrtc/rtc_base/synchronization/rw_lock_posix.cc"
    "${FLY_POSIX_ROOT}/client/FlyFeatures/flyServer.cpp"
    "${FLY_POSIX_ROOT}/client/FlyFeatures/AutoUpdatePosix.cpp"
    "${FLY_POSIX_ROOT}/jsoncpp/jsoncpp.cpp"
    "${FLY_POSIX_ROOT}/maxminddb/data-pool.c"
    "${FLY_POSIX_ROOT}/maxminddb/maxminddb.c"
)

# StringDefs.cpp is generated from StringDefs.h (like MakeDefs.exe on MSVC).
find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(FLY_STRINGDEFS_CPP "${CMAKE_CURRENT_BINARY_DIR}/generated/StringDefs.cpp")
add_custom_command(
    OUTPUT "${FLY_STRINGDEFS_CPP}"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/generated"
    COMMAND ${Python3_EXECUTABLE} "${FLY_POSIX_ROOT}/cmake/generate_stringdefs.py"
        "${FLY_POSIX_ROOT}/client/StringDefs.h" "${FLY_STRINGDEFS_CPP}"
    DEPENDS "${FLY_POSIX_ROOT}/client/StringDefs.h" "${FLY_POSIX_ROOT}/cmake/generate_stringdefs.py"
    COMMENT "Generating StringDefs.cpp"
    VERBATIM
)
list(APPEND CLIENT_CORE_SOURCES "${FLY_STRINGDEFS_CPP}")

add_library(flylinkdc_core STATIC ${CLIENT_CORE_SOURCES})
set_target_properties(flylinkdc_core PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_include_directories(flylinkdc_core BEFORE PRIVATE "${FLY_POSIX_ROOT}/client/webrtc")

target_include_directories(flylinkdc_core BEFORE PUBLIC
    "${FLY_POSIX_ROOT}/boost"
    "${FLY_POSIX_ROOT}"
    "${FLY_POSIX_ROOT}/client"
    "${FLY_POSIX_ROOT}/leveldb/include"
    "${FLY_POSIX_ROOT}/jsoncpp/include"
    "${FLY_POSIX_ROOT}/selene/include"
    "${FLY_POSIX_ROOT}/lua"
    "${FLY_POSIX_ROOT}/libtorrent/include"
    "${FLY_POSIX_ROOT}/MediaInfoLib/Source"
    "${FLY_POSIX_ROOT}/ZenLib/Source"
    "${FLY_POSIX_ROOT}/maxminddb"
)

target_compile_definitions(flylinkdc_core PUBLIC
    NDEBUG
    UNICODE
    _UNICODE
    FLYLINKDC_USE_HTTPLIB
    FLYLINKDC_USE_LASTIP_AND_USER_RATIO
    FLYLINKDC_USE_SQLITE
    FLYLINKDC_USE_EXT_JSON
    RIP_USE_CONNECTION_AUTODETECT
    FLYLINKDC_USE_DOS_GUARD
    _GNU_SOURCE
    BOOST_ALL_NO_LIB
)
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    target_compile_definitions(flylinkdc_core PUBLIC SIZEOF_LONG=8)
endif()

target_link_libraries(flylinkdc_core PUBLIC
    flyhttp
    flylinkdc_zlib
    flylinkdc_bzip2
    flylinkdc_leveldb
    flylinkdc_lua
    flylinkdc_libtorrent
    flylinkdc_boost_thread
    OpenSSL::SSL
    OpenSSL::Crypto
    Threads::Threads
    ${CMAKE_DL_LIBS}
)
if(APPLE)
    target_link_libraries(flylinkdc_core PUBLIC
        "-framework CoreFoundation"
        "-framework SystemConfiguration"
    )
endif()

# Source list of the core-linked wxWidgets client (mirrors flylinkdc_wx_core.vcxproj).
set(FLYLINK_WX_CORE_SOURCES
    "${FLY_POSIX_ROOT}/windows/wxADLSearchFrame.cpp"
    "${FLY_POSIX_ROOT}/windows/wxCDMDebugFrame.cpp"
    "${FLY_POSIX_ROOT}/windows/wxCoreBridgeStubs.cpp"
    "${FLY_POSIX_ROOT}/windows/wxFavHubsFrame.cpp"
    "${FLY_POSIX_ROOT}/windows/wxFinishedFrame.cpp"
    "${FLY_POSIX_ROOT}/windows/wxFlylinkAppCore.cpp"
    "${FLY_POSIX_ROOT}/windows/wxFlylinkTaskBarIcon.cpp"
    "${FLY_POSIX_ROOT}/windows/wxHashProgressFrame.cpp"
    "${FLY_POSIX_ROOT}/windows/wxHubFrame.cpp"
    "${FLY_POSIX_ROOT}/windows/wxMainFrame.cpp"
    "${FLY_POSIX_ROOT}/windows/wxPMFrame.cpp"
    "${FLY_POSIX_ROOT}/windows/wxPublicHubsFrame.cpp"
    "${FLY_POSIX_ROOT}/windows/wxQueueFrame.cpp"
    "${FLY_POSIX_ROOT}/windows/wxSearchFrame.cpp"
    "${FLY_POSIX_ROOT}/windows/wxSettingsDialog.cpp"
    "${FLY_POSIX_ROOT}/windows/wxTextFrame.cpp"
    "${FLY_POSIX_ROOT}/windows/wxTransfersPane.cpp"
    "${FLY_POSIX_ROOT}/windows/wxUsersFrame.cpp"
    "${FLY_POSIX_ROOT}/windows/wxWaitingUsersFrame.cpp"
)
