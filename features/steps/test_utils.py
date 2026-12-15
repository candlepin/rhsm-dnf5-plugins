import time

from behave import step
import behave.runner

from common import start_rhc_daemon, stop_rhc_daemon


@step("wait '{number}' seconds")
def step_impl(context: behave.runner.Context, number: str):
    """
    Wait a given number of seconds. Could be a float value.
    :param context: behave context
    :param number: number of seconds to wait
    :return: None
    """
    time.sleep(float(number))


@step("rhc daemon is running")
def step_impl(context: behave.runner.Context):
    """
    Ensure that the rhc daemon (rhc-server) is running and that its Varlink
    socket exists. The daemon is started when it is not running (in the CI
    containers it is not managed by systemd). The daemon is automatically
    restarted by the after_scenario hook when a scenario stopped it.
    :param context: behave context
    :return: None
    """
    start_rhc_daemon()


@step("rhc daemon is not running")
def step_impl(context: behave.runner.Context):
    """
    Stop the rhc daemon (rhc-server) and remove its socket, so that plugins
    cannot connect to it. The after_scenario hook restarts the daemon, so
    that the following scenarios are not affected.
    :param context: behave context
    :return: None
    """
    stop_rhc_daemon()
    context._rhc_daemon_stopped = True
