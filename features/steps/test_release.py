import os
import configparser
import requests
import subprocess
import json

from behave import given, step, then
import behave.runner

from constants import RELEASEVER_FILE, DEFAULT_PRODUCT_CERT_DIR, PRODUCT_CERT_DIR, RHSM_CONFIG_FILE


@given("releasever file is empty")
def step_impl(context: behave.runner.Context):
    """
    Create empty /etc/dnf/vars/releasever file
    :param context: behave context
    :return: None
    """
    with open(RELEASEVER_FILE, "w") as release_file:
        release_file.write("")


@given("releasever file is deleted")
def step_impl(context: behave.runner.Context):
    """
    Delete releasever file /etc/dnf/vars/releasever, when it exists
    :param context: behave context
    :return: None
    """
    if os.path.exists(RELEASEVER_FILE):
        os.remove(RELEASEVER_FILE)


@step("releasever file contains")
def step_impl(context: behave.runner.Context):
    """
    Create releasever file /etc/dnf/vars/releasever with given content
    :param context: behave context
    :return: None
    """
    with open(RELEASEVER_FILE, "w") as release_file:
        release_file.write(context.text)


@step("releasever file contains expected content")
def step_impl(context: behave.runner.Context):
    """
    Verify that releasever file /etc/dnf/vars/releasever contains expected content
    :param context: behave context
    :return: None
    """
    with open(RELEASEVER_FILE, "r") as release_file:
        assert context.text in release_file.read()


@step("releasever file does not exists")
def step_impl(context: behave.runner.Context):
    """
    Verify that releasever file /etc/dnf/vars/releasever does not exist
    :param context: behave context
    :return: None
    """
    assert not os.path.exists(RELEASEVER_FILE)


@step("system has no default product certificate installed")
def step_impl(context: behave.runner.Context):
    """
    Verify that no product certificate is installed
    :param context: behave context
    :return: None
    """
    assert os.path.exists(DEFAULT_PRODUCT_CERT_DIR), f"Directory {DEFAULT_PRODUCT_CERT_DIR} does not exist"
    assert len(os.listdir(DEFAULT_PRODUCT_CERT_DIR)) == 0, f"Directory {DEFAULT_PRODUCT_CERT_DIR} is not empty"


@step("system has no product certificate installed")
def step_impl(context: behave.runner.Context):
    """
    Verify that no product certificate is installed
    :param context: behave context
    :return: None
    """
    assert os.path.exists(PRODUCT_CERT_DIR), f"Directory {PRODUCT_CERT_DIR} does not exist"
    assert len(os.listdir(PRODUCT_CERT_DIR)) == 0, f"Directory {PRODUCT_CERT_DIR} is not empty"


@step('release is set to "{release}" server side')
def step_impl(context: behave.runner.Context, release: str):
    """
    Set given release server side
    :param context: behave context
    :param release: string with releasever
    :return: None
    """
    config = configparser.ConfigParser()
    config.read(RHSM_CONFIG_FILE)

    hostname = config.get("server", "hostname")
    port = config.get("server", "port")
    prefix = config.get("server", "prefix")

    # Get consumer UUID using D-Bus
    result = subprocess.run(
        ["busctl", "call", "--json=short", "com.redhat.RHSM1", "/com/redhat/RHSM1/Consumer",
         "com.redhat.RHSM1.Consumer", "GetUuid", "s", ""],
        capture_output=True,
        text=True,
        check=True
    )

    # Parse UUID from JSON output
    json_output = json.loads(result.stdout)
    consumer_uuid = json_output["data"][0]

    # Make REST API call to set release
    body = '{"releaseVer": "' + release + '"}'
    url = f"https://{hostname}:{port}{prefix}/consumers/{consumer_uuid}"
    response = requests.put(
        url,
        auth=('admin', 'admin'),
        verify=False,
        headers={'Content-Type': 'application/json'},
        data=body
    )
    response.raise_for_status()

@step('release is unset server side')
def step_impl(context: behave.runner.Context):
    """
    Set given release server side
    :param context: behave context
    :param release: string with releasever
    :return: None
    """
    config = configparser.ConfigParser()
    config.read(RHSM_CONFIG_FILE)

    hostname = config.get("server", "hostname")
    port = config.get("server", "port")
    prefix = config.get("server", "prefix")

    # Get consumer UUID using D-Bus
    result = subprocess.run(
        ["busctl", "call", "--json=short", "com.redhat.RHSM1", "/com/redhat/RHSM1/Consumer",
         "com.redhat.RHSM1.Consumer", "GetUuid", "s", ""],
        capture_output=True,
        text=True,
        check=True
    )

    # Parse UUID from JSON output
    json_output = json.loads(result.stdout)
    consumer_uuid = json_output["data"][0]

    # Make REST API call to set release
    body = '{"releaseVer": ""}'
    url = f"https://{hostname}:{port}{prefix}/consumers/{consumer_uuid}"
    response = requests.put(
        url,
        auth=('admin', 'admin'),
        verify=False,
        headers={'Content-Type': 'application/json'},
        data=body
    )
    response.raise_for_status()


def parse_json_stdout(context: behave.runner.Context):
    """
    Parse the JSON document printed by the release plugin from stdout.

    The libdnf5 rhsm plugin prints an informational message to stdout
    ("This system has release set to ...") before the command output whenever
    the releasever variable is set. The plugin's JSON document is therefore
    the last non-empty line of stdout.
    """
    lines = [line for line in context.cmd_stdout.splitlines() if line.strip()]
    assert lines, "No output on stdout"
    return json.loads(lines[-1])


@then("command stdout is valid JSON with null current release")
def step_stdout_json_null_release(context: behave.runner.Context):
    """
    Assert that the command output is JSON with a null current release.
    """
    data = parse_json_stdout(context)
    assert data == {"current_release": None}, \
        f"Expected {{'current_release': None}}, got: {context.cmd_stdout}"


@then('command stdout is valid JSON with current release "{release}"')
def step_stdout_json_release(context: behave.runner.Context, release: str):
    """
    Assert that the command output is JSON with the given current release.
    """
    data = parse_json_stdout(context)
    assert data == {"current_release": release}, \
        f"Expected {{'current_release': '{release}'}}, got: {context.cmd_stdout}"
