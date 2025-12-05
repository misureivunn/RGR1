cmake_minimum_required(VERSION 3.10)
project(EncryptionAlgorithmRGR VERSION 1.0.0 LANGUAGES CXX)

# Set C++17 standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compiler flags
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -O2")

# Include directories
include_directories(${CMAKE_SOURCE_DIR}/include)

# Platform-specific library settings
if(WIN32)
    set(CMAKE_SHARED_LIBRARY_PREFIX "")
    set(CMAKE_SHARED_LIBRARY_SUFFIX ".dll")
elseif(APPLE)
    set(CMAKE_SHARED_LIBRARY_SUFFIX ".dylib")
else()
    set(CMAKE_SHARED_LIBRARY_SUFFIX ".so")
endif()

# Build dynamic libraries
add_library(ciphers SHARED src/ciphers.cpp)
target_include_directories(ciphers PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

add_library(filehandler SHARED src/file_handler.cpp)
target_include_directories(filehandler PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_link_libraries(filehandler PRIVATE ciphers)

add_library(utils SHARED src/utils.cpp)
target_include_directories(utils PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

# Build menu object file
add_library(menu OBJECT src/menu.cpp)
target_include_directories(menu PUBLIC ${CMAKE_SOURCE_DIR}/include)

# Build main executable
add_executable(encryption_app src/main.cpp)
target_link_libraries(encryption_app PRIVATE 
    ciphers 
    filehandler 
    utils
    menu
)

# Set RPATH for dynamic library loading
if(UNIX AND NOT APPLE)
    set_target_properties(encryption_app PROPERTIES
        INSTALL_RPATH "$ORIGIN"
        BUILD_WITH_INSTALL_RPATH TRUE
    )
elseif(APPLE)
    set_target_properties(encryption_app PROPERTIES
        INSTALL_RPATH "@executable_path"
        BUILD_WITH_INSTALL_RPATH TRUE
    )
endif()

# Installation rules
install(TARGETS encryption_app ciphers filehandler utils
    RUNTIME DESTINATION bin
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
)

install(DIRECTORY include/ DESTINATION include
    FILES_MATCHING PATTERN "*.h"
)

# CPack configuration for packaging
set(CPACK_PACKAGE_NAME "encryption-algorithm-rgr")
set(CPACK_PACKAGE_VENDOR "RGR Project")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Encryption and decryption application with multiple cipher algorithms")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_VERSION_MAJOR ${PROJECT_VERSION_MAJOR})
set(CPACK_PACKAGE_VERSION_MINOR ${PROJECT_VERSION_MINOR})
set(CPACK_PACKAGE_VERSION_PATCH ${PROJECT_VERSION_PATCH})
set(CPACK_PACKAGE_INSTALL_DIRECTORY "EncryptionRGR")

# Platform-specific packaging
if(WIN32)
    # NSIS installer for Windows
    set(CPACK_GENERATOR "NSIS")
    set(CPACK_NSIS_DISPLAY_NAME "Encryption Algorithm RGR")
    set(CPACK_NSIS_PACKAGE_NAME "Encryption Algorithm RGR")
    set(CPACK_NSIS_HELP_LINK "https://github.com/misureivunn/rgr")
    set(CPACK_NSIS_URL_INFO_ABOUT "https://github.com/misureivunn/rgr")
    set(CPACK_NSIS_MODIFY_PATH ON)
elseif(APPLE)
    # DMG for macOS
    set(CPACK_GENERATOR "DragNDrop")
    set(CPACK_DMG_VOLUME_NAME "Encryption Algorithm RGR")
    set(CPACK_DMG_FORMAT "UDZO")
elseif(UNIX)
    # DEB package for Debian/Ubuntu
    set(CPACK_GENERATOR "DEB")
    set(CPACK_DEBIAN_PACKAGE_MAINTAINER "RGR Project")
    set(CPACK_DEBIAN_PACKAGE_SECTION "utils")
    set(CPACK_DEBIAN_PACKAGE_PRIORITY "optional")
    set(CPACK_DEBIAN_PACKAGE_DESCRIPTION "Encryption and decryption application
 This application provides multiple encryption algorithms including:
 - Atbash cipher
 - Double transposition cipher
 - Magic square cipher
 Supports both text and binary file encryption/decryption.")
endif()

set(CPACK_RESOURCE_FILE_README "${CMAKE_SOURCE_DIR}/README.md")

include(CPack)
