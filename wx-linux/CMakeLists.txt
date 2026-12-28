cmake_minimum_required(VERSION 3.16)
project(flylinkdc_wx LANGUAGES CXX)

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
target_link_libraries(flylinkdc_wx PRIVATE ${wxWidgets_LIBRARIES})
