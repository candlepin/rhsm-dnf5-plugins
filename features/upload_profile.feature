Feature: DNF5 upload-profile plugin provides upload-profile command
  The dnf5 upload-profile plugin adds a new sub-command `upload-profile`
  and an alias `uploadprofile` to dnf5. The command uploads the combined
  profile (installed RPMs and enabled repositories) to the candlepin server
  via the Varlink API provided by rhc-server on /run/rhc/com.redhat.rhc.


  Scenario: upload-profile command is listed in dnf5 help
    When dnf5 help is displayed
    Then command stdout contains "upload-profile"


  Scenario: uploadprofile alias is listed in dnf5 help
    When dnf5 help is displayed
    Then command stdout contains "uploadprofile"
    And command stdout contains "Alias for 'upload-profile'"


  Scenario: upload-profile command displays help with options
    When dnf5 upload-profile help is displayed
    Then command stdout contains "upload-profile"
    And command stdout contains "--force"
    And command stdout contains "--async"


  Scenario: uploadprofile alias displays same help as upload-profile
    When dnf5 uploadprofile help is displayed
    Then command stdout contains "uploadprofile"
    And command stdout contains "--force"
    And command stdout contains "--async"


  Scenario: upload-profile fails on unregistered system
    Given system is not registered
    When dnf5 upload-profile is run
    Then command exit code is not 0
    And command combined output contains "not registered"


  Scenario: upload-profile with --force fails on unregistered system
    Given system is not registered
    When dnf5 upload-profile with "--force" is run
    Then command exit code is not 0
    And command combined output contains "not registered"


  Scenario: upload-profile with --async fails on unregistered system
    Given system is not registered
    When dnf5 upload-profile with "--async" is run
    Then command exit code is not 0


  Scenario: upload-profile succeeds on registered system
    Given system is registered against candlepin server
    When dnf5 upload-profile is run
    Then command exit code is 0
    And command stdout contains "Profile uploaded successfully"


  Scenario: upload-profile with --force succeeds on registered system
    Given system is registered against candlepin server
    When dnf5 upload-profile with "--force" is run
    Then command exit code is 0
    And command stdout contains "Profile uploaded successfully"


  Scenario: upload-profile with --force-upload alias succeeds on registered system
    Given system is registered against candlepin server
    When dnf5 upload-profile with "--force-upload" is run
    Then command exit code is 0
    And command stdout contains "Profile uploaded successfully"


  Scenario: upload-profile with --async succeeds on registered system
    Given system is registered against candlepin server
    When dnf5 upload-profile with "--async" is run
    Then command exit code is 0
    And command stdout contains "Profile upload started asynchronously"


  Scenario: uploadprofile alias succeeds on registered system
    Given system is registered against candlepin server
    When dnf5 uploadprofile is run
    Then command exit code is 0
    And command stdout contains "Profile uploaded successfully"


  Scenario: upload-profile with --force and --async succeeds on registered system
    Given system is registered against candlepin server
    When dnf5 upload-profile is run with "--force" and "--async"
    Then command exit code is 0
    And command stdout contains "Profile upload started asynchronously"
