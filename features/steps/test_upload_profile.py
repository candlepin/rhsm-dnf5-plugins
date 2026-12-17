from behave import when, then
import behave.runner

from common import run_in_context


@when("dnf5 help is displayed")
def step_impl(context: behave.runner.Context):
    run_in_context(context, "dnf5 --help", can_fail=True)


@when("dnf5 upload-profile help is displayed")
def step_impl(context: behave.runner.Context):
    run_in_context(context, "dnf5 upload-profile --help", can_fail=True)


@when("dnf5 uploadprofile help is displayed")
def step_impl(context: behave.runner.Context):
    run_in_context(context, "dnf5 uploadprofile --help", can_fail=True)


@when("dnf5 upload-profile is run")
def step_impl(context: behave.runner.Context):
    run_in_context(context, "dnf5 upload-profile", can_fail=True)


@when("dnf5 uploadprofile is run")
def step_impl(context: behave.runner.Context):
    run_in_context(context, "dnf5 uploadprofile", can_fail=True)


@when('dnf5 upload-profile with "{cli_option}" is run')
def step_impl(context: behave.runner.Context, cli_option: str):
    run_in_context(context, f"dnf5 upload-profile {cli_option}", can_fail=True)


@when('dnf5 upload-profile is run with "{cli_opt_1}" and "{cli_opt_2}"')
def step_impl(context: behave.runner.Context, cli_opt_1: str, cli_opt_2: str):
    run_in_context(context, f"dnf5 upload-profile {cli_opt_1} {cli_opt_2}", can_fail=True)


@then('command exit code is {code:d}')
def step_impl(context: behave.runner.Context, code: int):
    assert context.cmd_exitcode == code, (
        f'Expected exit code {code}, but got {context.cmd_exitcode}\n'
        f'stdout: {context.cmd_stdout}\nstderr: {context.cmd_stderr}'
    )


@then('command exit code is not 0')
def step_impl(context: behave.runner.Context):
    assert context.cmd_exitcode != 0, (
        f'Expected non-zero exit code, but got 0\n'
        f'stdout: {context.cmd_stdout}\nstderr: {context.cmd_stderr}'
    )


@then('command combined output contains "{text}"')
def step_impl(context: behave.runner.Context, text: str):
    combined = (context.cmd_stdout or "") + (context.cmd_stderr or "")
    assert text in combined, (
        f'Expected combined output to contain "{text}", but got:\n'
        f'stdout: {context.cmd_stdout}\nstderr: {context.cmd_stderr}'
    )


@then('command combined output does not contain "{text}"')
def step_impl(context: behave.runner.Context, text: str):
    combined = (context.cmd_stdout or "") + (context.cmd_stderr or "")
    assert text not in combined, (
        f'Expected combined output NOT to contain "{text}", but got:\n'
        f'stdout: {context.cmd_stdout}\nstderr: {context.cmd_stderr}'
    )
