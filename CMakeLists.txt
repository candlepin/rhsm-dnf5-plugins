message("Running CMake on rhsm dnf5 plugins...")
cmake_minimum_required(VERSION 3.21)

project(rhsm-dnf5-plugins LANGUAGES CXX C VERSION 1.0.0)

message("Building ${PROJECT_NAME} version ${PROJECT_VERSION}")

option(WITH_PLUGIN_PRODUCTID "Build with libdnf5 productid plugin" ON)
option(WITH_PLUGIN_RHSM "Build with libdnf5 rhsm plugin" ON)
option(WITH_PLUGIN_RELEASE "Build with dnf5 release plugin" ON)
option(WITH_TESTS "Build with unit tests" ON)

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

# libvarlink and uuid are only needed by the rhsm plugin
if(WITH_PLUGIN_RHSM)
    pkg_check_modules(LIBVARLINK REQUIRED IMPORTED_TARGET libvarlink)
    pkg_check_modules(UUID REQUIRED IMPORTED_TARGET uuid)
endif()


# Enable testing in our project
enable_testing()

# libdnf5 plugins
add_subdirectory("productid")
add_subdirectory("rhsm")

# dnf5 plugins
add_subdirectory("release")
