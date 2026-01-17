# CMakeLists.txt for NS2 Driver
# Build using Windows Driver Kit (WDK) and Visual Studio
#
# Prerequisites:
# - Windows 10/11 SDK
# - Windows Driver Kit (WDK) 10
# - Visual Studio 2019 or later with C++ development tools
#
# Build Instructions:
# 1. Open "Developer Command Prompt for VS"
# 2. cd NS2Driver
# 3. mkdir build && cd build
# 4. cmake .. -G "Visual Studio 16 2019" -A x64
# 5. msbuild NS2Driver.sln /p:Configuration=Release

cmake_minimum_required(VERSION 3.15)
project(NS2Driver VERSION 1.0.0 LANGUAGES CXX)

# Require Windows
if(NOT WIN32)
    message(FATAL_ERROR "This driver can only be built on Windows")
endif()

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Driver source files
set(DRIVER_SOURCES
    src/Driver.cpp
    src/Device.cpp
    src/Protocol.cpp
    src/IoQueue.cpp
    src/HidDescriptor.cpp
)

# Header files
set(DRIVER_HEADERS
    inc/Driver.h
)

# Create driver library
add_library(NS2Driver SHARED
    ${DRIVER_SOURCES}
    ${DRIVER_HEADERS}
    inf/NS2Driver.inf
)

# Include directories
target_include_directories(NS2Driver PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/inc
    "$ENV{WindowsSdkDir}Include/$ENV{WindowsSDKVersion}km"
    "$ENV{WindowsSdkDir}Include/$ENV{WindowsSDKVersion}shared"
    "$ENV{WindowsSdkDir}Include/$ENV{WindowsSDKVersion}um"
)

# Preprocessor definitions
target_compile_definitions(NS2Driver PRIVATE
    _WIN32_WINNT=0x0A00
    WINVER=0x0A00
    NTDDI_VERSION=0x0A000000
    UMDF_VERSION_MAJOR=2
    UMDF_VERSION_MINOR=31
    UNICODE
    _UNICODE
)

# Compiler flags
target_compile_options(NS2Driver PRIVATE
    /W4          # Warning level 4
    /WX          # Treat warnings as errors
    /Zi          # Debug information
    /Od          # Disable optimizations (Debug)
    /Oi          # Enable intrinsics
)

# Linker flags
target_link_options(NS2Driver PRIVATE
    /SUBSYSTEM:WINDOWS
    /DRIVER:WDM
    /ENTRY:FxDriverEntry
)

# Link WDF libraries
target_link_libraries(NS2Driver PRIVATE
    WdfDriverStubUm.lib
    ntdll.lib
    kernel32.lib
)

# Copy INF file to output directory
add_custom_command(TARGET NS2Driver POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy
        ${CMAKE_CURRENT_SOURCE_DIR}/inf/NS2Driver.inf
        $<TARGET_FILE_DIR:NS2Driver>/NS2Driver.inf
)

# Installation instructions
message(STATUS "")
message(STATUS "==================================================")
message(STATUS "NS2 Nintendo Switch Controller Driver")
message(STATUS "==================================================")
message(STATUS "")
message(STATUS "Build Type: ${CMAKE_BUILD_TYPE}")
message(STATUS "")
message(STATUS "After building:")
message(STATUS "1. Sign the driver (required for Windows 10/11)")
message(STATUS "2. Install using 'pnputil /add-driver NS2Driver.inf'")
message(STATUS "3. Connect your Nintendo Switch controller")
message(STATUS "")
message(STATUS "SWITCH 2 ADAPTATION:")
message(STATUS "When Switch 2 is released, update:")
message(STATUS "- Protocol.cpp (input parsing)")
message(STATUS "- NS2Driver.inf (hardware IDs)")
message(STATUS "- Driver.h (product ID constants)")
message(STATUS "==================================================")
message(STATUS "")
