# dnf5 plugin release

A DNF5 command plugin that implements the `dnf release` sub-command for
managing the RHEL release version (the `releasever` DNF variable).

This plugin is part of Epic CCT-3277 and is implemented incrementally:

* **CCT-1675** — `dnf release --show` (this document, also default when no flag)
* **CCT-1381** — `dnf release --list` (planned)
* **CCT-2059** — `dnf release --set <ver>` / `--unset` (planned)
* **CCT-1923** — integration tests for all verbs (planned)

## What it does (CCT-1675)

* Reads the current release from `RELEASEVER_FILE` (`/etc/dnf/vars/releasever`)
  via `release/utils.hpp::get_current_release()`. This mirrors the `rhc`
  Varlink method `com.redhat.rhsm.testing.content.release.GetCurrentRelease`,
  which reads the same file. Future `--set`/`--unset` will call the Varlink
  `SetRelease`/`UnsetRelease` methods so the server is updated; `--show` is
  local-only and works offline and in containers.

* Default behaviour: `dnf release` with no flag is identical to
  `dnf release --show` (per `subscription-manager release --show` being the
  default). This preserves the `subscription-manager release` UX.

* Output:
  * Human: `Release: 9.4` or `Release not set`
  * JSON (`--json`): `{"release":"9.4"}` or `{"release":null}`

* Container handling: The plugin does not attempt to sync `releasever` to the
  candlepin server; it only reads the local file. Running inside a container
  (detected via `/etc/rhsm-host` + `/etc/pki/entitlement-host` per
  `rhsm_utils.hpp::in_container()`) is therefore safe, but the plugin does not
  block reading — the file may still exist via host bind-mounts.

## Architecture

Per `AGENTS.md` the business logic lives in `utils.cpp` (unit-testable) and
the main plugin class (`release.cpp` + `release_cmd_plugin.cpp`) only handles
argument parsing, logging, and user interaction.

```
release/
  utils.hpp / utils.cpp          — trim, get_current_release(), format_release_output()
  release.hpp / release.cpp       — dnf5::ReleaseCommand (argument parser + run)
  release_cmd_plugin.cpp          — dnf5::IPlugin implementation
  CMakeLists.txt
  test_release_utils.cpp          — GoogleTest unit tests for utils
  release.conf                    — dnf5 plugin enablement
```

No logging occurs in `utils.cpp`; all errors are surfaced as exceptions and
caught in `ReleaseCommand::run()` where they are logged via `ctx.get_base().get_logger()`.

## Build

```console
mkdir build && cd build
cmake ..
make
ctest --output-on-failure
```

The plugin is installed to `${CMAKE_INSTALL_FULL_LIBDIR}/dnf5/plugins/` as
`release_cmd_plugin.so`.

## Testing

* Unit: `make test` runs `release_utils_unit_tests` (GoogleTest, valgrind-safe)
* Integration: `sudo behave features/release.feature` (requires DNF5 + plugin installed)

See `TESTING.md` and `features/README.md` for full harness.
