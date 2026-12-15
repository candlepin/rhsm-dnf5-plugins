import os
import subprocess
import time

from steps.constants import VARLINK_SOCKET

RHC_SERVER_BIN = "/usr/libexec/rhc/rhc-server"
RHC_SERVER_LOG_FILE = "/var/log/rhc/rhc-server.log"
RHC_SERVER_SOCKET_TIMEOUT_SECONDS = 10.0


def run(cmd, shell=True, cwd=None):
    """
    Run a command.
    Return exitcode, stdout, stderr
    """

    proc = subprocess.Popen(
        cmd,
        shell=shell,
        cwd=cwd,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        universal_newlines=True,
        errors="surrogateescape",
    )

    stdout, stderr = proc.communicate()
    return proc.returncode, stdout, stderr


def run_in_context(context, cmd, can_fail=False, expected_exit_code=None, **run_args):
    """
    Run a command in the context of a behave scenario.
    :param context: behave context
    :param cmd: command to run
    :param can_fail: whether the command can fail without raising an error
    :param expected_exit_code: expected exit code of the command
    :param run_args: additional arguments to pass to subprocess.Popen
    :return: None
    """
    if getattr(context, "faketime", None) is not None:
        cmd = "NO_FAKE_STAT=1 " + context.faketime + cmd

    if getattr(context, "fake_kernel_release", None) is not None:
        cmd = context.fake_kernel_release + cmd

    if getattr(context, "lc_all", None) is not None:
        cmd = context.lc_all + cmd

    context.cmd = cmd

    if hasattr(context.scenario, "working_dir") and "cwd" not in run_args:
        run_args["cwd"] = context.scenario.working_dir

    context.cmd_exitcode, context.cmd_stdout, context.cmd_stderr = run(cmd, **run_args)

    if expected_exit_code is not None:
        if expected_exit_code != context.cmd_exitcode:
            raise AssertionError(
                f'Running command "{cmd}" had unexpected exit code: {context.cmd_exitcode}\n'
                f'stdout: {context.cmd_stdout}\nstderr: {context.cmd_stderr}'
            )
    elif not can_fail and context.cmd_exitcode != 0:
        raise AssertionError(
            f'Running command "{cmd}" failed: {context.cmd_exitcode}\n'
            f'stdout: {context.cmd_stdout}\nstderr: {context.cmd_stderr}'
        )


def rhc_daemon_running():
    """
    Return True when the rhc daemon (rhc-server) process is running.
    """
    exitcode, _, _ = run("pgrep -x rhc-server")
    return exitcode == 0


def start_rhc_daemon():
    """
    Start the rhc daemon (rhc-server), unless it is already running, and wait
    until its Varlink socket appears. This is a no-op when the daemon runs
    under systemd (e.g. rhcd.service on a real host); in that case do not
    start a second instance.
    """
    if os.path.exists(VARLINK_SOCKET):
        return

    os.makedirs(os.path.dirname(RHC_SERVER_LOG_FILE), exist_ok=True)
    with open(RHC_SERVER_LOG_FILE, "a") as log_file:
        # start_new_session=True detaches the daemon from this process, so it
        # keeps running after the scenario (and the test process) ends.
        subprocess.Popen(
            [RHC_SERVER_BIN],
            stdout=log_file,
            stderr=log_file,
            start_new_session=True,
        )

    deadline = time.monotonic() + RHC_SERVER_SOCKET_TIMEOUT_SECONDS
    while time.monotonic() < deadline:
        if os.path.exists(VARLINK_SOCKET):
            return
        time.sleep(0.1)

    raise AssertionError(
        f"rhc daemon did not create its Varlink socket {VARLINK_SOCKET} "
        f"within {RHC_SERVER_SOCKET_TIMEOUT_SECONDS} seconds"
    )


def stop_rhc_daemon():
    """
    Stop the rhc daemon (rhc-server) and remove its stale socket, so that
    plugins cannot connect to it anymore.
    """
    run("pkill -x rhc-server")
    if os.path.exists(VARLINK_SOCKET):
        os.remove(VARLINK_SOCKET)
