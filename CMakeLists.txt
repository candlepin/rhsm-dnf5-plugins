message("Running CMake on rhsm dnf5 plugins...")
cmake_minimum_required(VERSION 3.21)

project(rhsm-dnf5-plugins LANGUAGES CXX C VERSION 1.0.0)

message("Building ${PROJECT_NAME} version ${PROJECT_VERSION}")

option(WITH_PLUGIN_PRODUCTID "Build with libdnf5 productid plugin" ON)
option(WITH_PLUGIN_RHSM "Build with libdnf5 rhsm plugin" ON)
option(WITH_TESTS "Build with unit tests" ON)
option(WITH_PLUGIN_UPLOAD_PROFILE "Build with dnf5 upload-profile plugin" ON)

# C++ standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# warnings
add_compile_options(-Wall -Wextra -Werror)
add_compile_options(-Wcast-align -Wformat-nonliteral -Wmissing-format-attribute -Wredundant-decls -Wsign-compare -Wsign-conversion -Wtype-limits -Wuninitialized -Wwrite-strings)
add_compile_options(-Werror=unused-result -Wodr)

# linker options
if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    # clang doesn't support this option
    add_link_options(-Wl,--as-needed)
endif()

# Install plugins to /usr/local/lib64/ by default
include(GNUInstallDirs)

find_package(GTest OPTIONAL_COMPONENTS)
find_package(PkgConfig REQUIRED)
pkg_check_modules(OPENSSL REQUIRED IMPORTED_TARGET libcrypto libssl)
pkg_check_modules(JSONCPP REQUIRED IMPORTED_TARGET jsoncpp)
pkg_check_modules(LIBDNF5 REQUIRED IMPORTED_TARGET libdnf5)

# libdnf5-cli is required only by upload-profile plugin
if(WITH_PLUGIN_UPLOAD_PROFILE)
    pkg_check_modules(LIBDNF5_CLI REQUIRED libdnf5-cli)
    # Try to find dnf5 headers. On Fedora, they are provided by dnf5-devel.
    # If not found, we give a helpful error message.
    # Allow override via -DDNF5_INCLUDE_DIR=...
    if(NOT DNF5_INCLUDE_DIR)
        find_path(DNF5_INCLUDE_DIR
                NAMES dnf5/context.hpp dnf5/iplugin.hpp
                PATHS /usr/include /usr/local/include
                NO_DEFAULT_PATH
        )
    endif()
    if(NOT DNF5_INCLUDE_DIR)
        find_path(DNF5_INCLUDE_DIR
                NAMES dnf5/context.hpp
                PATHS /usr/include
        )
    endif()
    # Fallback for development/test environment where headers were extracted to /tmp
    if(NOT DNF5_INCLUDE_DIR)
        find_path(DNF5_INCLUDE_DIR
                NAMES dnf5/context.hpp
                PATHS /tmp/extracted/usr/include
                NO_DEFAULT_PATH
        )
    endif()

    if(NOT DNF5_INCLUDE_DIR)
        message(FATAL_ERROR
                "dnf5 headers not found. Install dnf5-devel and libdnf5-cli-devel:\n"
                "  sudo dnf install dnf5-devel libdnf5-cli-devel")
    endif()

    message(STATUS "Found dnf5 headers in: ${DNF5_INCLUDE_DIR}")

endif()

# libvarlink is needed only by the rhsm, upload-profile plugins
if(WITH_PLUGIN_RHSM OR WITH_PLUGIN_UPLOAD_PROFILE)
    pkg_check_modules(LIBVARLINK REQUIRED IMPORTED_TARGET libvarlink)
endif()

# uuid is needed by rhsm and upload-profile plugins (for correlation_id)
if(WITH_PLUGIN_RHSM OR WITH_PLUGIN_UPLOAD_PROFILE)
    pkg_check_modules(UUID REQUIRED IMPORTED_TARGET uuid)
endif()

# Enable testing in our project
enable_testing()

# libdnf5 plugins
add_subdirectory("productid")
add_subdirectory("rhsm")

# dnf5 plugins
add_subdirectory("upload_profile")
