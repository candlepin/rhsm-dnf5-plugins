import os
import signal
import subprocess
import time

from steps.constants import VARLINK_SOCKET

RHC_SERVER_BIN = "/usr/libexec/rhc/rhc-server"
RHC_SERVER_LOG_FILE = "/var/log/rhc/rhc-server.log"
RHC_SERVER_PID_FILE = "/run/rhc/rhc-server.pid"
RHC_SERVER_SOCKET_TIMEOUT_SECONDS = 10.0
RHC_SERVER_STOP_TIMEOUT_SECONDS = 10.0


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


def _rhc_server_pid():
    """
    Return the PID of the running rhc daemon (rhc-server), or None when the
    daemon does not track its PID (e.g. a test fake) or the PID file cannot
    be read.
    """
    try:
        with open(RHC_SERVER_PID_FILE, "r") as pid_file:
            return int(pid_file.read().strip())
    except (OSError, ValueError):
        return None


def _rhc_daemon_alive(pid):
    """
    Return True when a process with the given PID is running.
    """
    if pid is None:
        return False
    try:
        os.kill(pid, 0)
    except ProcessLookupError:
        return False
    except PermissionError:
        # The process exists, but it belongs to another user. Treat it as
        # running, so it is not signaled with SIGKILL below.
        return True
    return True


def _terminate_rhc_daemon(pid):
    """
    Terminate the rhc daemon and wait until it exits. Sends SIGKILL when the
    daemon does not exit after SIGTERM within the timeout.
    """
    for stop_signal in (signal.SIGTERM, signal.SIGKILL):
        try:
            os.kill(pid, stop_signal)
        except OSError:
            return
        deadline = time.monotonic() + RHC_SERVER_STOP_TIMEOUT_SECONDS
        while time.monotonic() < deadline:
            if not _rhc_daemon_alive(pid):
                return
            time.sleep(0.1)


def start_rhc_daemon():
    """
    Start the rhc daemon (rhc-server), unless it is already running, and wait
    until its Varlink socket appears. This is a no-op when the daemon runs
    under systemd (e.g. rhcd.service on a real host); in that case do not
    start a second instance.
    """
    if os.path.exists(VARLINK_SOCKET):
        return

    # A daemon instance without its socket (e.g. one that still holds the
    # PID lock after its socket was removed) would make a new instance exit
    # at startup without ever creating the socket. Stop it first.
    stop_rhc_daemon()

    os.makedirs(os.path.dirname(RHC_SERVER_LOG_FILE), exist_ok=True)
    with open(RHC_SERVER_LOG_FILE, "a") as log_file:
        # start_new_session=True detaches the daemon from this process, so it
        # keeps running after the scenario (and the test process) ends.
        daemon = subprocess.Popen(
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

    # Do not leave a broken daemon behind: it holds the PID lock and would
    # make any instance started by a later scenario exit at startup.
    daemon.terminate()
    try:
        daemon.wait(timeout=RHC_SERVER_STOP_TIMEOUT_SECONDS)
    except subprocess.TimeoutExpired:
        daemon.kill()
        daemon.wait()

    # Remove any files the daemon still managed to create despite the
    # timeout: a stale socket file would make a later scenario think the
    # daemon is running and skip starting a fresh instance.
    for stale_file in (VARLINK_SOCKET, RHC_SERVER_PID_FILE):
        try:
            os.remove(stale_file)
        except FileNotFoundError:
            # Another cleanup path may already have removed this file.
            pass

    raise AssertionError(
        f"rhc daemon did not create its Varlink socket {VARLINK_SOCKET} "
        f"within {RHC_SERVER_SOCKET_TIMEOUT_SECONDS} seconds"
    )


def stop_rhc_daemon():
    """
    Stop the rhc daemon (rhc-server) and remove its stale socket and PID
    file, so that plugins cannot connect to it anymore. This is meant for
    CI containers where the daemon is started by the test suite itself; on
    a real host the daemon runs under systemd and should not be stopped
    this way.
    """
    pid = _rhc_server_pid()
    if _rhc_daemon_alive(pid):
        _terminate_rhc_daemon(pid)

    # Remove files left behind by the daemon (a fake test daemon does not
    # create the PID file at all).
    for path in (VARLINK_SOCKET, RHC_SERVER_PID_FILE):
        if os.path.exists(path):
            os.remove(path)
