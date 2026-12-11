#include "upload_profile.hpp"

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <format>
#include <stdexcept>
#include <string>
#include <string_view>
#include <sys/epoll.h>
#include <unistd.h>
#include <uuid/uuid.h>
#include <varlink.h>
#include <libdnf5/utils/bgettext/bgettext-lib.h>

#define UUID_STR_LEN 37

std::string upload_generate_uuid() {
    uuid_t uuid;
    uuid_generate(uuid);
    char uuid_str[UUID_STR_LEN];
    uuid_unparse_lower(uuid, uuid_str);
    return std::string(uuid_str);
}

std::string upload_get_locale() {
    for (const char * const var : {"LC_ALL", "LC_MESSAGES", "LANG"}) {
        if (const char * const value = std::getenv(var); value != nullptr && value[0] != '\0') {
            return std::string(value);
        }
    }
    return "C.UTF-8";
}

static void initialize_upload_metadata(VarlinkObject * metadata) {
    constexpr auto user_agent = "dnf5 plugin upload-profile";
    varlink_object_set_string(metadata, "user_agent", user_agent);

    const std::string correlation_id = upload_generate_uuid();
    varlink_object_set_string(metadata, "correlation_id", correlation_id.c_str());

    const std::string locale = upload_get_locale();
    varlink_object_set_string(metadata, "locale", locale.c_str());
}

static long profile_reply_callback(
    VarlinkConnection * connection,
    const char * error,
    VarlinkObject * parameters,
    uint64_t flags,
    void * userdata) {
    (void)connection;
    (void)parameters;
    (void)flags;
    if (const auto * ctx = static_cast<VarlinkUploadCTX *>(userdata); ctx->result) {
        ctx->result->finished = true;
        if (error) {
            ctx->result->error = error;
        }
    }
    return 0;
}

VarlinkUploadCTX::VarlinkUploadCTX() {
    if (const long res = varlink_connection_new(&connection, UPLOAD_PROFILE_VARLINK_SOCKET); res < 0) {
        throw std::runtime_error(std::format("Failed to connect: {}", varlink_error_string(-res)));
    }

    varlink_fd = varlink_connection_get_fd(connection);
    if (varlink_fd < 0) {
        connection = varlink_connection_free(connection);
        throw std::runtime_error("Failed to fetch Varlink file descriptor.");
    }

    epoll_fd = epoll_create1(0);
    if (epoll_fd == -1) {
        connection = varlink_connection_free(connection);
        throw std::runtime_error("epoll_create1 failed");
    }

    epoll_event ev = {};
    ev.events = EPOLLIN;
    ev.data.fd = varlink_fd;

    if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, varlink_fd, &ev) == -1) {
        close(epoll_fd);
        epoll_fd = -1;
        connection = varlink_connection_free(connection);
        throw std::runtime_error("epoll_ctl configuration failed");
    }
}

VarlinkUploadCTX::~VarlinkUploadCTX() {
    if (epoll_fd != -1) {
        close(epoll_fd);
        epoll_fd = -1;
    }
    if (connection != nullptr) {
        connection = varlink_connection_free(connection);
    }
}

void VarlinkUploadCTX::call_send_profile(const bool force, const bool oneway) const {
    VarlinkObject *parameters = nullptr;
    VarlinkObject *metadata = nullptr;

    varlink_object_new(&parameters);
    varlink_object_new(&metadata);
    initialize_upload_metadata(metadata);
    varlink_object_set_object(parameters, "metadata", metadata);

    if (force) {
        varlink_object_set_bool(parameters, "force", true);
    }

    const uint64_t flags = oneway ? VARLINK_CALL_ONEWAY : 0;

    VarlinkReplyFunc callback = nullptr;
    void * userdata = nullptr;
    if (!oneway) {
        callback = profile_reply_callback;
        userdata = const_cast<VarlinkUploadCTX *>(this);
    }

    const long res = varlink_connection_call(
        connection,
        "com.redhat.rhsm.testing.content.profile.Send",
        parameters,
        flags,
        callback,
        userdata);

    varlink_object_unref(metadata);
    varlink_object_unref(parameters);

    if (res < 0) {
        throw std::runtime_error(
            std::format("Call com.redhat.rhsm.testing.content.profile.Send() failed: {}", varlink_error_string(-res)));
    }
}

void VarlinkUploadCTX::run_event_loop() const {
    epoll_event events[UPLOAD_EPOLL_MAX_EVENTS];

    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(UPLOAD_TOTAL_WAIT_TIMEOUT_MS);

    while (result && !result->finished) {
        const auto now = std::chrono::steady_clock::now();
        if (now >= deadline) {
            throw std::runtime_error(
                std::format("Timed out waiting for Varlink reply after {} ms", UPLOAD_TOTAL_WAIT_TIMEOUT_MS));
        }
        const auto remaining_ms =
            std::chrono::duration_cast<std::chrono::milliseconds>(deadline - now).count();

        const int wait_timeout_ms = static_cast<int>(std::min<long long>(UPLOAD_EPOLL_WAIT_TIMEOUT_MS, remaining_ms));

        const int num_trig_events = epoll_wait(epoll_fd, events, UPLOAD_EPOLL_MAX_EVENTS, wait_timeout_ms);
        if (num_trig_events < 0) {
            if (errno == EINTR) {
                continue;
            }
            throw std::runtime_error(std::format(
                "epoll_wait() failed: {}", std::error_code(errno, std::generic_category()).message()));
        }

        for (int i = 0; i < num_trig_events; ++i) {
            if (events[i].data.fd != varlink_fd) {
                continue;
            }

            if (events[i].events & (EPOLLHUP | EPOLLERR)) {
                throw std::runtime_error("Varlink connection closed before reply was received");
            }

            if (events[i].events & EPOLLIN) {
                if (const long ret = varlink_connection_process_events(connection, events[i].events); ret < 0) {
                    throw std::runtime_error(
                        std::format("Error processing Varlink data: {}", varlink_error_string(-ret)));
                }
            }
        }
    }
}

// TODO: Refactor CONSUMER_CERT_DIR and has_consumer_certificate(). This code should be shared
//       with rhsm plugin and other plugins that need to check for consumer certificates.
//       This is duplicated code, but it's not worth the effort to refactor it right now.

constexpr const char * CONSUMER_CERT_DIR = "/etc/pki/consumer/";

static bool has_consumer_certificate(const std::filesystem::path &consumer_cert_dir) {
    namespace fs = std::filesystem;

    if (!fs::exists(consumer_cert_dir) || !fs::is_directory(consumer_cert_dir)) {
        return false;
    }
    return std::ranges::any_of(
        fs::directory_iterator(consumer_cert_dir),
        fs::directory_iterator(),
        [](const auto &entry) {
            return entry.path().extension() == ".pem";
        });
}

enum class ProfileVarlinkError { SystemNotRegistered, ProfileNotSupported, Unknown };

static ProfileVarlinkError parse_profile_varlink_error(const std::string_view error) {
    if (error == "com.redhat.rhsm.testing.content.profile.SystemNotRegistered") {
        return ProfileVarlinkError::SystemNotRegistered;
    }
    if (error == "com.redhat.rhsm.testing.content.profile.ProfileNotSupported") {
        return ProfileVarlinkError::ProfileNotSupported;
    }
    return ProfileVarlinkError::Unknown;
}

void send_profile(const bool force, const bool oneway) {
    VarlinkUploadCTX ctx;
    UploadProfileResult result;
    ctx.result = &result;

    if (oneway && !has_consumer_certificate(std::filesystem::path(CONSUMER_CERT_DIR))) {
        throw std::runtime_error("Consumer certificate not found");
    }

    ctx.call_send_profile(force, oneway);

    if (oneway) {
        // For oneway we do not expect a reply; the call was sent with
        // VARLINK_CALL_ONEWAY and the server will not reply. Returning
        // here closes the connection in the destructor, which flushes the
        // outbound buffer.
        return;
    }

    ctx.run_event_loop();

    if (!result.error.empty()) {
        switch (parse_profile_varlink_error(result.error)) {
            case ProfileVarlinkError::SystemNotRegistered:
                throw std::runtime_error(_("System is not registered"));
            case ProfileVarlinkError::ProfileNotSupported:
                throw std::runtime_error(_("Profile upload not supported by server"));
            case ProfileVarlinkError::Unknown:
                throw std::runtime_error(std::format("Varlink error: {}", result.error));
        }
    }
}
