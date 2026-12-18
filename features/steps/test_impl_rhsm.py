from behave import given, when, then

import json
import os
import shutil

from common import run_in_context

from constants import (
    ENTITLEMENT_CERT_DIR,
    RELEASEVER_FILE,
    RHSM_HOST_CONFIG_DIR,
    ENTITLEMENT_HOST_CERT_DIR
)


@given("system is not registered")
def step_impl(context):
    """
    Ensure the system is not registered. If currently registered, disconnect.
    :param context: behave context
    :return: None
    """
    cmd = "rhc status --format json"
    run_in_context(context, cmd, can_fail=True)
    result = json.loads(context.cmd_stdout)
    if result["rhsm_connected"]:
        cmd = "rhc disconnect"
        run_in_context(context, cmd, can_fail=False)


@given("entitlement certificates are removed")
def step_impl(context):
    """
    Back up and remove all entitlement certificates from /etc/pki/entitlement/.
    Certificates are restored by the after_scenario hook in environment.py.
    :param context: behave context
    :return: None
    """
    if not os.path.isdir(ENTITLEMENT_CERT_DIR):
        return

    for filename in os.listdir(ENTITLEMENT_CERT_DIR):
        if filename.endswith(".pem"):
            src = os.path.join(ENTITLEMENT_CERT_DIR, filename)
            dst = os.path.join(context.entitlement_backup_dir, filename)
            shutil.move(src, dst)


@given('release is set to "{release}"')
def step_impl(context, release):
    """
    Write a release version to /etc/dnf/vars/releasever.
    The file is removed by the after_scenario hook in environment.py.
    :param context: behave context
    :param release: release version string
    :return: None
    """
    os.makedirs(os.path.dirname(RELEASEVER_FILE), exist_ok=True)
    with open(RELEASEVER_FILE, "w") as f:
        f.write(release + "\n")


@given("system operates in container mode")
def step_impl(context):
    """
    Simulate container mode by creating the RHSM host directories that the
    plugin uses to detect a UBI container environment.
    Directories are removed by the after_scenario hook in environment.py.
    :param context: behave context
    :return: None
    """
    os.makedirs(RHSM_HOST_CONFIG_DIR, exist_ok=True)
    os.makedirs(ENTITLEMENT_HOST_CERT_DIR, exist_ok=True)
    context._container_mode_active = True


@when("dnf5 command is run")
def step_impl(context):
    """
    Run a lightweight dnf5 command that triggers the rhsm plugin's
    post_base_setup hook.
    :param context: behave context
    :return: None
    """
    run_in_context(context, "dnf5 repolist", can_fail=True)


@when('dnf5 command "{command}" is run')
def step_impl(context, command):
    """
    Run an arbitrary dnf5 command, e.g. a command provided by a dnf5 command
    plugin like "release" or "upload-profile".
    :param context: behave context
    :param command: the dnf5 command including its arguments
    :return: None
    """
    run_in_context(context, f"dnf5 {command}", can_fail=True)


@then("command exit code is {exit_code:d}")
def step_impl(context, exit_code):
    """
    Assert that the command run in the previous step exited with the given
    exit code.
    :param context: behave context
    :param exit_code: expected exit code
    :return: None
    """
    assert context.cmd_exitcode == exit_code, (
        f"Expected exit code {exit_code}, but got: {context.cmd_exitcode}\n"
        f"stdout: {context.cmd_stdout}\nstderr: {context.cmd_stderr}"
    )


@then('command stdout contains "{text}"')
def step_impl(context, text):
    """
    Assert that command stdout contains the expected text.
    :param context: behave context
    :param text: expected substring
    :return: None
    """
    assert text in context.cmd_stdout, (
        f'Expected stdout to contain "{text}", but got:\n{context.cmd_stdout}'
    )


@then('command stderr contains "{text}"')
def step_impl(context, text):
    """
    Assert that command stderr contains the expected text.
    :param context: behave context
    :param text: expected substring
    :return: None
    """
    assert text in context.cmd_stderr, (
        f'Expected stderr to contain "{text}", but got:\n{context.cmd_stderr}'
    )


@then('command stdout does not contain "{text}"')
def step_impl(context, text):
    """
    Assert that command stdout does NOT contain the given text.
    :param context: behave context
    :param text: unexpected substring
    :return: None
    """
    assert text not in context.cmd_stdout, (
        f'Expected stdout NOT to contain "{text}", but got:\n{context.cmd_stdout}'
    )


@then('command stderr does not contain "{text}"')
def step_impl(context, text):
    """
    Assert that command stderr does NOT contain the given text.
    :param context: behave context
    :param text: unexpected substring
    :return: None
    """
    assert text not in context.cmd_stderr, (
        f'Expected stderr NOT to contain "{text}", but got:\n{context.cmd_stderr}'
    )
