#ifndef UPLOAD_PROFILE_HPP
#define UPLOAD_PROFILE_HPP

#include <filesystem>
#include <string>
#include <varlink.h>

constexpr const char * UPLOAD_PROFILE_VARLINK_SOCKET = "unix:/run/rhc/com.redhat.rhc";

#define UPLOAD_EPOLL_MAX_EVENTS 10

// Wait 10 seconds for response (value in milliseconds)
#define UPLOAD_EPOLL_WAIT_TIMEOUT_MS 10000

// Wait 30 seconds for all responses
#define UPLOAD_TOTAL_WAIT_TIMEOUT_MS 30000

/// Result of a profile upload Varlink call. Shared with the reply callback
/// as its userdata.
struct UploadProfileResult {
    bool finished = false;
    std::string error;
};

/// RAII wrapper holding the Varlink connection and epoll instance for a
/// single profile upload operation.
class VarlinkUploadCTX {
public:
    VarlinkUploadCTX();
    ~VarlinkUploadCTX();

    VarlinkUploadCTX(const VarlinkUploadCTX &) = delete;
    VarlinkUploadCTX & operator=(const VarlinkUploadCTX &) = delete;
    VarlinkUploadCTX(VarlinkUploadCTX &&) = delete;
    VarlinkUploadCTX & operator=(VarlinkUploadCTX &&) = delete;

    /// Information about the upload, shared with the reply callback.
    UploadProfileResult * result = nullptr;

    /// Call com.redhat.rhsm.testing.content.profile.Send with optional
    /// force flag and oneway semantics.
    void call_send_profile(bool force, bool oneway) const;

    /// Drive the epoll event loop until the reply is received or the
    /// overall deadline expires.
    void run_event_loop() const;

private:
    VarlinkConnection * connection = nullptr;
    int epoll_fd = -1;
    int varlink_fd = -1;
};

/// Generate a random RFC 4122 version 4 UUID.
std::string upload_generate_uuid();

/// Determine the current locale from the environment.
std::string upload_get_locale();

/// Send the combined profile to the candlepin server via Varlink.
///
/// When @p force is true the call is made with {"force": true}.
/// When @p oneway is true the call is made with VARLINK_CALL_ONEWAY and
/// no reply is waited for; otherwise the call blocks until a reply or
/// error is received.
///
/// Throws std::runtime_error on connection failure, timeout or Varlink
/// error.
void send_profile(bool force, bool oneway);

#endif  // UPLOAD_PROFILE_HPP
