#ifndef RHSM_DNF5_PLUGINS_RELEASE_UTILS_HPP
#define RHSM_DNF5_PLUGINS_RELEASE_UTILS_HPP

#include <optional>
#include <string>

// Path of the Varlink socket provided by the rhc daemon (rhc-server).
constexpr const char *VARLINK_SOCKET_FILEPATH = "unix:/run/rhc/com.redhat.rhc";

// How long to wait for a single poll() call before re-checking the deadline.
constexpr int WAIT_TIMEOUT_MS = 10000;

// Do not wait for the Varlink reply longer than this in total, in milliseconds.
constexpr int TOTAL_WAIT_TIMEOUT_MS = 30000;

// Ask the rhc daemon (over Varlink) for the release this system is currently
// locked to. Returns the release string, or std::nullopt when no release is
// set. Throws std::runtime_error when the Varlink service is unreachable,
// fails to answer, or answers with an error.
std::optional<std::string> get_current_release();

// Normalize a release string received from the rhc daemon: surrounding
// whitespace (including the trailing newline stored in the releasever file)
// is stripped, and a value that is empty afterwards means that no release
// is set.
std::optional<std::string> normalize_release(std::optional<std::string> release);

// Escape a string so that it can be safely embedded in a JSON document.
std::string json_escape(const std::string &value);

// Render the output of "dnf release" for the given release. When "json" is
// false, the output is human readable:
//   Current release: 9.4
//   Release not set
// When "json" is true, the output is a machine readable JSON document:
//   {"current_release": "9.4"}
//   {"current_release": null}
std::string format_release_output(const std::optional<std::string> &release, bool json);

#endif
