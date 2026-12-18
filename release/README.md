# release

A dnf5 command plugin that shows the release this system is currently locked
to.

```
$ dnf release
Current release: 11.2

$ dnf release --json
{"current_release": "11.2"}
```

When no release is set:

```
$ dnf release
Release not set

$ dnf release --json
{"current_release": null}
```

## Options

* `--show` — show the current release (this is also the default action of the
  command, the option only makes it explicit)
* `--json` — print the current release as a JSON document instead of a human
  readable text. The JSON document is the last line of stdout: other plugins
  (for example the libdnf5 `rhsm` plugin, which prints "This system has
  release set to ...") may print informational messages to stdout before it

## How it works

The plugin calls the `GetCurrentRelease()` method of the
`com.redhat.rhsm.testing.content.release` Varlink interface provided by the
rhc daemon (`rhc-server`). The daemon reads the local `/etc/dnf/vars/releasever`
file and returns its content, or `null` when no release is set. The plugin
itself does not communicate with the entitlement (candlepin) server.

The plugin is enabled by default. It can be disabled in
`/etc/dnf/dnf5-plugins/release.conf`:

```ini
[main]
enabled = no
```
