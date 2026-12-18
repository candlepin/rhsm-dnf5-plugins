message("Running CMake on rhsm dnf5 plugins...")
cmake_minimum_required(VERSION 3.21)

project(rhsm-dnf5-plugins LANGUAGES CXX C VERSION 1.0.0)

message("Building ${PROJECT_NAME} version ${PROJECT_VERSION}")

option(WITH_PLUGIN_PRODUCTID "Build with libdnf5 productid plugin" ON)
option(WITH_PLUGIN_RHSM "Build with libdnf5 rhsm plugin" ON)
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

# Fedora Rawhide is moving to merged /usr (/usr/lib64 -> /usr/lib).  The
# location of dnf5/libdnf5 plugins must follow the libdir that libdnf5/dnf5
# were built against, not whatever GNUInstallDirs guesses for the build
# host.  Query it from libdnf5.pc when available; fall back to GNUInstallDirs.
# Use a prefix-relative destination so rpmbuild's DESTDIR staging and
# documented default prefix (/usr/local) remain intact — the plugin is still
# placed where libdnf5 expects it when CMAKE_INSTALL_PREFIX=/usr (the
# packaging case, verified by successful rpmbuild on both Fedora latest and
# Rawhide).
pkg_get_variable(LIBDNF5_LIBDIR libdnf5 libdir)
if(LIBDNF5_LIBDIR)
    # Convert absolute /usr/lib64 → relative lib64 for install() DESTINATION.
    # When the build prefix is /usr (rpmbuild), this yields the same path as
    # CMAKE_INSTALL_FULL_LIBDIR but derived from libdnf5.pc; for a default
    # /usr/local prefix it keeps the install prefix-relative and avoids
    # bypassing CMAKE_INSTALL_PREFIX.
    if(LIBDNF5_LIBDIR MATCHES "^${CMAKE_INSTALL_PREFIX}/(.+)$")
        set(RHSM_LIBDIR "${CMAKE_MATCH_1}")
    else()
        # libdir outside prefix (e.g. system /usr/lib64 while prefix is
        # /usr/local) — fall back to GNUInstallDirs full path handling via
        # CMAKE_INSTALL_LIBDIR to keep prefix-relative behavior.
        set(RHSM_LIBDIR "${CMAKE_INSTALL_LIBDIR}")
    endif()
    message(STATUS "Using libdnf5 libdir from pkg-config: ${LIBDNF5_LIBDIR} -> RHSM_LIBDIR=${RHSM_LIBDIR}")
else()
    set(RHSM_LIBDIR "${CMAKE_INSTALL_LIBDIR}")
    message(STATUS "Using GNUInstallDirs libdir: ${RHSM_LIBDIR}")
endif()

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
