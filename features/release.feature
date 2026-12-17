Feature: Release plugin --show command
  The release dnf5 plugin should display current release version
  from /etc/dnf/vars/releasever. Default command (no flag) and
  explicit --show should behave identically. --json should produce
  machine-readable output.

  Scenario: Default command shows release when releasever is set
    Given release is set to "9.4"
    When dnf release command is run
    Then command output contains "Release: 9.4"
    And release is unset

  Scenario: --show flag shows release when releasever is set
    Given release is set to "9.4"
    When dnf release --show command is run
    Then command output contains "Release: 9.4"
    And release is unset

  Scenario: Default command shows not set when releasever is absent
    Given releasever file is deleted
    When dnf release command is run
    Then command output contains "Release not set"

  Scenario: --show flag shows not set when releasever is absent
    Given releasever file is deleted
    When dnf release --show command is run
    Then command output contains "Release not set"

  Scenario: --json outputs JSON with release when set
    Given release is set to "9.4"
    When dnf release --json command is run
    Then command output contains "{\"release\":\"9.4\"}"
    And release is unset

  Scenario: --json outputs JSON null when not set
    Given releasever file is deleted
    When dnf release --json command is run
    Then command output contains "{\"release\":null}"

  Scenario: --show --json outputs JSON with release
    Given release is set to "9.4"
    When dnf release --show --json command is run
    Then command output contains "{\"release\":\"9.4\"}"
    And release is unset

  Scenario: Release value is trimmed
    Given releasever file contains "  8.6  "
    When dnf release command is run
    Then command output contains "Release: 8.6"
    And release is unset
