from behave import given, when, then

import os

from common import run_in_context

RELEASEVER_FILE = "/etc/dnf/vars/releasever"


@given("releasever file is deleted")
def step_impl(context):
    """
    Ensure releasever file does not exist.
    """
    if os.path.exists(RELEASEVER_FILE):
        os.remove(RELEASEVER_FILE)
    context._releasever_created = False
    context._releasever_deleted = True


@given('releasever file contains "{content}"')
def step_impl(context, content):
    """
    Write raw content to releasever file.
    """
    os.makedirs(os.path.dirname(RELEASEVER_FILE), exist_ok=True)
    with open(RELEASEVER_FILE, "w") as f:
        f.write(content)
    context._releasever_created = True


@when("dnf release command is run")
def step_impl(context):
    """
    Run dnf release with no arguments (default = --show).
    """
    run_in_context(context, "dnf release", can_fail=True)


@when("dnf release --show command is run")
def step_impl(context):
    """
    Run dnf release --show.
    """
    run_in_context(context, "dnf release --show", can_fail=True)


@when("dnf release --json command is run")
def step_impl(context):
    """
    Run dnf release --json (default verb + json).
    """
    run_in_context(context, "dnf release --json", can_fail=True)


@when("dnf release --show --json command is run")
def step_impl(context):
    """
    Run dnf release --show --json.
    """
    run_in_context(context, "dnf release --show --json", can_fail=True)


@then('command output contains "{text}"')
def step_impl(context, text):
    """
    Assert that combined stdout+stderr contains expected text.
    Plugin may output to stdout via print_output or stderr.
    Handles escaped JSON in feature file (\" -> ").
    """
    # Unescape Gherkin-escaped quotes for JSON checks
    text_unescaped = text.replace('\\"', '"').replace("\\'", "'")
    combined = (context.cmd_stdout or "") + (context.cmd_stderr or "")
    if text in combined or text_unescaped in combined:
        return
    raise AssertionError(
        f'Expected output to contain "{text}" (unescaped: "{text_unescaped}"), but got:\n'
        f'stdout: {context.cmd_stdout}\nstderr: {context.cmd_stderr}'
    )


@then("release is unset")
def step_impl(context):
    """
    Clean up releasever file after scenario.
    """
    if os.path.exists(RELEASEVER_FILE):
        os.remove(RELEASEVER_FILE)
    context._releasever_created = False
