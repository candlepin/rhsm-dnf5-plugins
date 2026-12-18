#include "release_utils.hpp"

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <chrono>
#include <cstdint>
#include <format>
#include <memory>
#include <stdexcept>
#include <string>
#include <sys/poll.h>
#include <system_error>
#include <unistd.h>
#include <utility>
#include <varlink.h>

namespace {

// State of the pending GetCurrentRelease() method call, filled in by the
// reply callback once the rhc daemon answers.
struct GetCurrentReleaseReply {
    bool finished{false};
    std::optional<std::string> release{std::nullopt};
    std::string error;
};


// Callback invoked by libvarlink when the reply to GetCurrentRelease()
// arrives. It must not throw: the error is stored in the reply and re-thrown
// by the caller once the event loop finishes.
long get_current_release_reply_callback(
        VarlinkConnection *connection,
        const char *error,
        VarlinkObject *parameters,
        uint64_t flags,
        void *userdata) {
    (void)connection;
    (void)flags;
    auto *reply = static_cast<GetCurrentReleaseReply *>(userdata);

    reply->finished = true;

    if (error != nullptr) {
        reply->error = std::format("Error received: {}", error);
        return true;
    }

    // The reply is (release: ?string). A null or missing "release" means
    // that no release is set; anything else is the release string itself.
    // Be tolerant of a missing field: some rhc-server versions (e.g. 0.3.19
    // used in CI) omit the field instead of serializing JSON null.
    const char *release = nullptr;
    const long res = varlink_object_get_string(parameters, "release", &release);
    if (res >= 0) {
        if (release != nullptr) {
            reply->release = std::string(release);
        } else {
            reply->release = std::nullopt;
        }
    } else if (res == -VARLINK_ERROR_INVALID_TYPE || res == -VARLINK_ERROR_UNKNOWN_FIELD) {
        // JSON null or missing field: no release is set.
        reply->release = std::nullopt;
    } else {
        reply->error = std::format(
                "Unexpected reply: the 'release' field is missing ({})", varlink_error_string(-res));
    }

    return true;
}


// Drive the poll() event loop until the reply arrives or the deadline passes.
void wait_for_reply(VarlinkConnection *connection, int varlink_fd, GetCurrentReleaseReply &reply) {
    // Do not wait for the reply indefinitely: give up after at most
    // TOTAL_WAIT_TIMEOUT_MS milliseconds measured from now.
    const auto deadline =
            std::chrono::steady_clock::now() + std::chrono::milliseconds(TOTAL_WAIT_TIMEOUT_MS);

    while (reply.finished == false) {
        const auto now = std::chrono::steady_clock::now();
        if (now >= deadline) {
            throw std::runtime_error(std::format(
                    "Timed out waiting for the Varlink reply after {} ms", TOTAL_WAIT_TIMEOUT_MS));
        }
        const auto remaining_ms =
                std::chrono::duration_cast<std::chrono::milliseconds>(deadline - now).count();

        // Never block longer than the remaining overall budget, and keep the
        // per-call cap so a stalled connection is noticed promptly.
        const int wait_timeout_ms = static_cast<int>(std::min<long long>(WAIT_TIMEOUT_MS, remaining_ms));

        pollfd fds = {};
        fds.fd = varlink_fd;
        // Ask libvarlink which events it wants: POLLIN to receive the reply,
        // and POLLOUT only while a partial write still needs to be flushed.
        // The EPOLL* flag values libvarlink returns match the POLL* values
        // on Linux, so they can be used interchangeably.
        const uint32_t varlink_events = varlink_connection_get_events(connection);
        fds.events = static_cast<short>(varlink_events & (POLLIN | POLLOUT));

        const int poll_res = poll(&fds, 1, wait_timeout_ms);
        if (poll_res < 0) {
            // A signal can interrupt poll() while the call is still
            // outstanding. Retry the wait instead; the overall deadline
            // checked above still bounds the loop.
            if (errno == EINTR) {
                continue;
            }
            throw std::runtime_error(std::format(
                    "poll() failed: {}",
                    std::error_code(errno, std::generic_category()).message()));
        }
        if (poll_res == 0) {
            continue;
        }

        // Ready to read or write: tell libvarlink to parse the buffer
        // stream and route the reply to get_current_release_reply_callback().
        // This is done *before* checking POLLHUP below: a peer that closes
        // the connection right after sending the reply sets
        // POLLIN|POLLHUP together, and the buffered reply must win.
        if (fds.revents & (POLLIN | POLLOUT)) {
            if (const long ret = varlink_connection_process_events(
                        connection, static_cast<uint32_t>(fds.revents));
                    ret < 0) {
                throw std::runtime_error(std::format(
                        "Error processing Varlink wire frame data: {}", varlink_error_string(-ret)));
            }
            if (reply.finished) {
                return;
            }
        }

        // A hangup or error on the socket means the peer disconnected (or
        // the connection broke) before the reply arrived. Fail promptly
        // instead of spinning on the still-ready socket until the deadline.
        if (fds.revents & (POLLHUP | POLLERR)) {
            throw std::runtime_error("Varlink connection closed before the reply was received");
        }
    }
}

}  // namespace

std::optional<std::string> get_current_release() {
    GetCurrentReleaseReply reply;

    // Try to create a connection to the Varlink service
    VarlinkConnection *connection = nullptr;
    if (const long res = varlink_connection_new(&connection, VARLINK_SOCKET_FILEPATH); res < 0) {
        throw std::runtime_error(std::format(
                "Failed to connect to the Varlink service: {}", varlink_error_string(-res)));
    }
    // varlink_connection_free() fully releases the connection: it frees the
    // pending callbacks and the connection struct itself.
    std::unique_ptr<VarlinkConnection, decltype(&varlink_connection_free)> connection_guard(
            connection, &varlink_connection_free);

    // GetCurrentRelease() does not take any parameters, but an (empty)
    // parameters object is still expected by varlink_connection_call().
    VarlinkObject *parameters = nullptr;
    if (varlink_object_new(&parameters) < 0) {
        throw std::runtime_error("Failed to create the Varlink parameters object");
    }
    std::unique_ptr<VarlinkObject, decltype(&varlink_object_unref)> parameters_guard(
            parameters, &varlink_object_unref);

    // Try to call the Varlink method
    const long call_res = varlink_connection_call(
            connection,
            "com.redhat.rhsm.testing.content.release.GetCurrentRelease",
            parameters,
            0,
            get_current_release_reply_callback,
            &reply);
    if (call_res < 0) {
        throw std::runtime_error(std::format(
                "Call com.redhat.rhsm.testing.content.release.GetCurrentRelease() failed: {}",
                varlink_error_string(-call_res)));
    }

    // Extract the raw connection file descriptor needed for poll()
    const int varlink_fd = varlink_connection_get_fd(connection);
    if (varlink_fd < 0) {
        throw std::runtime_error("Failed to fetch the Varlink connection file descriptor");
    }

    wait_for_reply(connection, varlink_fd, reply);

    if (!reply.error.empty()) {
        throw std::runtime_error(reply.error);
    }

    return normalize_release(std::move(reply.release));
}

std::optional<std::string> normalize_release(std::optional<std::string> release) {
    if (!release.has_value()) {
        return std::nullopt;
    }

    std::string value = *release;

    // Strip surrounding whitespace. The rhc daemon returns the raw content of
    // the releasever file, which conventionally ends with a newline.
    const auto is_space = [](unsigned char c) { return std::isspace(c) != 0; };
    value.erase(
            std::find_if_not(value.rbegin(), value.rend(), is_space).base(), value.end());
    value.erase(
            value.begin(), std::find_if_not(value.begin(), value.end(), is_space));

    if (value.empty()) {
        return std::nullopt;
    }
    return value;
}

std::string json_escape(const std::string &value) {
    std::string escaped;
    escaped.reserve(value.size());

    for (const char c : value) {
        switch (c) {
            case '"':
                escaped += "\\\"";
                break;
            case '\\':
                escaped += "\\\\";
                break;
            case '\b':
                escaped += "\\b";
                break;
            case '\f':
                escaped += "\\f";
                break;
            case '\n':
                escaped += "\\n";
                break;
            case '\r':
                escaped += "\\r";
                break;
            case '\t':
                escaped += "\\t";
                break;
            default:
                if (static_cast<unsigned char>(c) < 0x20) {
                    // Control characters have no JSON escape sequence;
                    // encode them as \u00XX.
                    escaped += std::format("\\u{:04x}", static_cast<unsigned char>(c));
                } else {
                    escaped += c;
                }
        }
    }

    return escaped;
}

std::string format_release_output(const std::optional<std::string> &release, bool json) {
    if (json) {
        if (release.has_value()) {
            return std::format("{{\"current_release\": \"{}\"}}", json_escape(*release));
        }
        return "{\"current_release\": null}";
    }

    if (release.has_value()) {
        return std::format("Current release: {}", *release);
    }
    return "Release not set";
}
