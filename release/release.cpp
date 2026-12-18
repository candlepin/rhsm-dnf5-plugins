#include "release.hpp"

#include "release_utils.hpp"

#include <dnf5/context.hpp>
#include <libdnf5-cli/exception.hpp>
#include <libdnf5-cli/exit-codes.hpp>
#include <libdnf5/utils/bgettext/bgettext-mark-domain.h>

#include <iostream>
#include <memory>
#include <optional>
#include <string>

using namespace libdnf5::cli;

void ReleaseCommand::set_parent_command() {
    auto * arg_parser_parent_cmd = get_session().get_argument_parser().get_root_command();
    auto * arg_parser_this_cmd = get_argument_parser_command();
    arg_parser_parent_cmd->register_command(arg_parser_this_cmd);
}

void ReleaseCommand::set_argument_parser() {
    auto & ctx = get_context();
    auto & parser = ctx.get_argument_parser();

    auto & cmd = *get_argument_parser_command();
    cmd.set_description("Show the release this system is currently locked to");

    // Showing the current release is also the default action of the command;
    // --show only makes that explicit.
    show_option =
            dynamic_cast<libdnf5::OptionBool *>(parser.add_init_value(std::make_unique<libdnf5::OptionBool>(false)));
    auto * show_arg = parser.add_new_named_arg("show");
    show_arg->set_long_name("show");
    show_arg->set_description("Show the current release (default action)");
    show_arg->set_const_value("true");
    show_arg->link_value(show_option);
    cmd.register_named_arg(show_arg);

    json_option =
            dynamic_cast<libdnf5::OptionBool *>(parser.add_init_value(std::make_unique<libdnf5::OptionBool>(false)));
    auto * json_arg = parser.add_new_named_arg("json");
    json_arg->set_long_name("json");
    json_arg->set_description("Print the current release as a JSON document instead of a human readable text");
    json_arg->set_const_value("true");
    json_arg->link_value(json_option);
    cmd.register_named_arg(json_arg);
}

void ReleaseCommand::run() {
    const bool json = json_option->get_value();

    // --show is the default action of this command, so it does not change
    // the behavior. It is accepted for explicitness and for symmetry with
    // future options like --set and --unset.
    (void)show_option;

    try {
        const std::optional<std::string> release = get_current_release();
        std::cout << format_release_output(release, json) << std::endl;
    } catch (const std::exception & ex) {
        throw CommandExitError(
                static_cast<int>(ExitCode::ERROR), M_("Failed to get the current release: {}"), std::string(ex.what()));
    }
}
