cmake_minimum_required(VERSION 3.16)
project(flylinkdc_wx LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(wxWidgets 3.2 REQUIRED COMPONENTS core base aui adv richtext net xml)
include(${wxWidgets_USE_FILE})

get_filename_component(ROOT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
set(WX_UI_DIR "${ROOT_DIR}/windows")

# Core library, flyhttp and vendored dependencies built with OpenSSL 3.
include("${ROOT_DIR}/cmake/FlylinkPosixCore.cmake")

add_executable(flyhttp_test "${CMAKE_CURRENT_SOURCE_DIR}/flyhttp_test.cpp")
target_link_libraries(flyhttp_test PRIVATE flyhttp)

# Linux wx UI shell (without full core startup)
file(GLOB WX_UI_SOURCES "${WX_UI_DIR}/wx*.cpp")
# Entry points and global stubs not used by the non-core shell.
list(FILTER WX_UI_SOURCES EXCLUDE REGEX "wxFlylinkAppCore\\.cpp$")
list(FILTER WX_UI_SOURCES EXCLUDE REGEX "wxCoreBridgeStubs\\.cpp$")
list(FILTER WX_UI_SOURCES EXCLUDE REGEX "wxMiniMain\\.cpp$")
list(FILTER WX_UI_SOURCES EXCLUDE REGEX "wxMacSmoke\\.cpp$")

add_executable(flylinkdc_wx ${WX_UI_SOURCES})
target_include_directories(flylinkdc_wx PRIVATE "${WX_UI_DIR}" "${ROOT_DIR}/client")
target_compile_definitions(flylinkdc_wx PRIVATE FLYLINKDC_USE_WX)
target_link_libraries(flylinkdc_wx PRIVATE flylinkdc_core ${wxWidgets_LIBRARIES})

# Full wxWidgets client linked with the core (mirrors flylinkdc_wx_core.vcxproj).
option(FLYLINK_BUILD_WX_CORE "Build wxWidgets client linked with flylinkdc_core" ON)
if(FLYLINK_BUILD_WX_CORE)
    add_executable(flylinkdc_wx_core ${FLYLINK_WX_CORE_SOURCES})
    target_include_directories(flylinkdc_wx_core PRIVATE "${WX_UI_DIR}" "${ROOT_DIR}/client")
    target_compile_definitions(flylinkdc_wx_core PRIVATE FLYLINKDC_USE_WX FLYLINKDC_WITH_CORE)
    target_link_libraries(flylinkdc_wx_core PRIVATE flylinkdc_core ${wxWidgets_LIBRARIES})
endif()
