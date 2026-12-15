# setup conditional build
if(NOT WITH_PLUGIN_RELEASE)
    return()
endif()

# set gettext domain for translations
add_definitions(-DGETTEXT_DOMAIN=\"rhsm-dnf5-plugins\")

# Disable lib prefix
set(CMAKE_MODULE_LINKER_FLAGS "${CMAKE_MODULE_LINKER_FLAGS} -Wl,-z,undefs")

add_library(release_cmd_plugin MODULE
    release.cpp
    release.hpp
    release_cmd_plugin.cpp
    utils.hpp
    utils.cpp
)

# disable the 'lib' prefix in order to create release_cmd_plugin.so
set_target_properties(release_cmd_plugin PROPERTIES PREFIX "")

# Link dependencies - dnf5 plugins need dnf5 and libdnf5
find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBDNF5 REQUIRED IMPORTED_TARGET libdnf5)

target_link_libraries(release_cmd_plugin PRIVATE PkgConfig::LIBDNF5)
# dnf5 library provides Context, Command, IPlugin
find_library(DNF5_LIB dnf5)
if(DNF5_LIB)
    target_link_libraries(release_cmd_plugin PRIVATE ${DNF5_LIB})
endif()
target_link_libraries(release_cmd_plugin PRIVATE dnf5)

# common_obj is built by dnf5 but may not exist in standalone build; ignore if missing
# libdnf5-cli needed for argument parser
pkg_check_modules(LIBDNF5_CLI REQUIRED IMPORTED_TARGET libdnf5-cli)
target_link_libraries(release_cmd_plugin PRIVATE PkgConfig::LIBDNF5_CLI)

install(TARGETS release_cmd_plugin LIBRARY DESTINATION "${CMAKE_INSTALL_FULL_LIBDIR}/dnf5/plugins/")

# Enable testing
enable_testing()

# Unit testing of release utility functions
add_executable(test_release_utils test_release_utils.cpp utils.cpp)
target_link_libraries(test_release_utils gtest)
add_test(NAME release_utils_unit_tests COMMAND test_release_utils)
