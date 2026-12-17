# setup conditional build
if(NOT WITH_PLUGIN_UPLOAD_PROFILE)
    return()
endif()

# set gettext domain for translations
add_definitions(-DGETTEXT_DOMAIN=\"rhsm-dnf5-plugins\")

add_library(upload_profile MODULE upload_profile_plugin.cpp upload_profile_cmd.cpp upload_profile.cpp)

target_include_directories(upload_profile PRIVATE ${DNF5_INCLUDE_DIR})
target_include_directories(upload_profile PRIVATE ${LIBDNF5_INCLUDE_DIRS})
target_include_directories(upload_profile PRIVATE ${LIBDNF5_CLI_INCLUDE_DIRS})
target_include_directories(upload_profile PRIVATE ${LIBVARLINK_INCLUDE_DIRS})
target_include_directories(upload_profile PRIVATE ${UUID_INCLUDE_DIRS})

target_compile_options(upload_profile PRIVATE ${LIBDNF5_CFLAGS_OTHER} ${LIBDNF5_CLI_CFLAGS_OTHER} ${LIBVARLINK_CFLAGS_OTHER} ${UUID_CFLAGS_OTHER})

# Link against libdnf5 and libdnf5-cli. Linking against 'dnf5' is optional
# because symbols are resolved at runtime from the dnf5 binary.
# We try to link if the library exists, otherwise we just rely on -z undefs.
find_library(DNF5_LIBRARY dnf5)
if(DNF5_LIBRARY)
    message(STATUS "Found dnf5 library: ${DNF5_LIBRARY}")
    target_link_libraries(upload_profile PRIVATE ${DNF5_LIBRARY})
else()
    message(STATUS "dnf5 library not found as separate .so - using runtime resolution (expected)")
endif()

target_link_libraries(upload_profile PRIVATE ${LIBDNF5_LIBRARIES})
target_link_libraries(upload_profile PRIVATE ${LIBDNF5_CLI_LIBRARIES})
target_link_libraries(upload_profile PRIVATE PkgConfig::LIBVARLINK)
# uuid is needed for generate_uuid()
target_link_libraries(upload_profile PRIVATE PkgConfig::UUID)

# Handle fmt, json-c, etc. via pkg-config link flags
target_link_directories(upload_profile PRIVATE ${LIBDNF5_LIBRARY_DIRS} ${LIBDNF5_CLI_LIBRARY_DIRS} ${LIBVARLINK_LIBRARY_DIRS})

install(TARGETS upload_profile LIBRARY DESTINATION ${CMAKE_INSTALL_FULL_LIBDIR}/dnf5/plugins/)

# Install dnf5 alias for upload-profile -> uploadprofile
install(FILES "upload-profile-alias.conf" DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/dnf5/aliases.d/")

set_target_properties(upload_profile PROPERTIES PREFIX "")