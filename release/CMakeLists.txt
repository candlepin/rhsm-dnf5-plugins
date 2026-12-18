if(NOT WITH_PLUGIN_RELEASE)
    return()
endif()

add_definitions(-DGETTEXT_DOMAIN=\"rhsm-dnf5-plugins-release\")

add_library(release_cmd_plugin MODULE
    release.cpp
    release_cmd_plugin.cpp
    release_utils.cpp
)
set_target_properties(release_cmd_plugin PROPERTIES PREFIX "")
target_include_directories(release_cmd_plugin PRIVATE ${DNF5_INCLUDE_DIR})
# The dnf5:: symbols (IPlugin, Command, Context) are provided by the dnf5
# executable itself and are intentionally left undefined here; they are
# resolved from the executable's dynamic symbol table when the module is
# loaded. libdnf5 and libdnf5-cli are linked normally.
target_link_libraries(release_cmd_plugin PRIVATE
    PkgConfig::LIBDNF5
    PkgConfig::LIBDNF5_CLI
    PkgConfig::LIBVARLINK
    stdc++exp
)

install(TARGETS release_cmd_plugin
    LIBRARY DESTINATION "${CMAKE_INSTALL_FULL_LIBDIR}/dnf5/plugins/"
)
install(FILES "release.conf"
    DESTINATION "${CMAKE_INSTALL_FULL_SYSCONFDIR}/dnf/dnf5-plugins"
)

if(WITH_TESTS)
    # Unit testing of release utility functions
    add_executable(test_release_utils test_release_utils.cpp release_utils.cpp)
    target_link_libraries(test_release_utils gtest PkgConfig::LIBVARLINK stdc++exp)
    add_test(NAME release_utils_unit_tests COMMAND test_release_utils)
endif()
