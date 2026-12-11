dnf5 plugin upload-profile
============================

A dnf5 plugin that provides the `upload-profile` command for uploading the
combined package profile to the Red Hat Subscription Management server.

The plugin adds a new sub-command `upload-profile` to `dnf5` and a
compatibility alias `uploadprofile` (listed under **Compatibility Aliases**
in `dnf5 --help`). When invoked, it gathers the list of installed RPMs and
enabled repositories and uploads it via the Varlink API provided by
`rhc-server` on the socket `/run/rhc/com.redhat.rhc`.

Varlink integration
-------------------
On every invocation the plugin calls the Varlink method
`com.redhat.rhsm.testing.content.profile.Send`. The call follows the same
pattern as the `rhsm` libdnf5 plugin (epoll-based event loop, timeout handling):

CLI options
-----------
- `dnf upload-profile` -- synchronous upload. Waits for the reply and prints
  `Profile uploaded successfully` on success. On Varlink errors
  `SystemNotRegistered` and `ProfileNotSupported` it throws a user-visible
  `runtime_error` (`System is not registered`, `Profile upload not supported`).

- `--force` / `--force-upload` -- when present the Varlink call is sent with
  `{"force": true}`. `--force-upload` is kept for backward compatibility with
  RHEL 10.

- `--async` -- sends the same `Send` method as a one-way call
  (`VARLINK_CALL_ONEWAY`) and returns immediately without waiting for a reply.
  Prints `Profile upload started asynchronously`. This is the fire-and-forget
  variant intended for callers that must not block, mirroring the `rhsm`
  plugin's async profile upload.

The plugin prints errors to `stderr` and re-throws so `dnf5` exits non-zero
on failure.

Installation
------------
The plugin is built as `upload_profile.so` and installed to
`${CMAKE_INSTALL_LIBDIR}/dnf5/plugins/` (e.g. `/usr/lib64/dnf5/plugins/`).
The alias is installed as `/usr/share/dnf5/aliases.d/upload-profile-alias.conf`:

Both are packaged in `libdnf5-plugins-rhsm` when built with
`-DWITH_PLUGIN_UPLOAD_PROFILE=ON` (default, requires `dnf5-devel`,
`libdnf5-cli`, `libvarlink`, `uuid`).

Testing
-------
Unit-testable helpers are in `upload_profile.cpp`; integration tests are in
`features/upload_profile.feature` (behave) and cover help output, the
`uploadprofile` alias, unregistered vs. registered flows, and the `--force`
and `--async` variants.
