// Copyright Contributors to the RHSM DNF5 plugins project.
// SPDX-License-Identifier: GPL-3.0-only

#ifndef RHSM_DNF5_PLUGINS_RELEASE_UTILS_HPP
#define RHSM_DNF5_PLUGINS_RELEASE_UTILS_HPP

#include <filesystem>
#include <optional>
#include <string>

namespace release_utils {

constexpr const char * RELEASEVER_FILE = "/etc/dnf/vars/releasever";

/// Trim leading and trailing whitespace from string
std::string trim(const std::string & input);

/// Read current release from file.
/// Returns std::nullopt if file does not exist, is empty, or contains only whitespace.
/// Throws std::runtime_error on I/O error (e.g., permission denied, read error).
std::optional<std::string> get_current_release(
    const std::filesystem::path & releasever_file = RELEASEVER_FILE);

/// Format release output for display.
/// If json_format is true, returns JSON like {"release":"9.4"} or {"release":null}
/// Otherwise returns human-readable "Release: 9.4" or "Release not set"
std::string format_release_output(
    const std::optional<std::string> & release, bool json_format);

}  // namespace release_utils

#endif  // RHSM_DNF5_PLUGINS_RELEASE_UTILS_HPP
