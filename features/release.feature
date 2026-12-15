Feature: dnf5 release command
  The dnf5 "release" command plugin shows the release this system is
  currently locked to. It asks the rhc daemon over Varlink and prints either
  a human readable message or a JSON document.

  Scenario: Release is not set
    Given rhc daemon is running
    And releasever file is deleted
    When dnf5 command "release" is run
    Then command exit code is 0
    And command stdout contains "Release not set"


  Scenario: Release is set
    Given rhc daemon is running
    And release is set to "9.4"
    When dnf5 command "release" is run
    Then command exit code is 0
    And command stdout contains "Current release: 9.4"


  Scenario: Release is not set when queried with --show
    Given rhc daemon is running
    And releasever file is deleted
    When dnf5 command "release --show" is run
    Then command exit code is 0
    And command stdout contains "Release not set"


  Scenario: Release is shown with --show when it is set
    Given rhc daemon is running
    And release is set to "9.4"
    When dnf5 command "release --show" is run
    Then command exit code is 0
    And command stdout contains "Current release: 9.4"


  Scenario: Release is not set in JSON output
    Given rhc daemon is running
    And releasever file is deleted
    When dnf5 command "release --json" is run
    Then command exit code is 0
    And command stdout is valid JSON with null current release


  Scenario: Release is set in JSON output
    Given rhc daemon is running
    And release is set to "9.4"
    When dnf5 command "release --json" is run
    Then command exit code is 0
    And command stdout is valid JSON with current release "9.4"


  Scenario: Command fails when the rhc daemon is not running
    Given rhc daemon is not running
    When dnf5 command "release" is run
    Then command exit code is 1
    And command stderr contains "Failed to get the current release"
