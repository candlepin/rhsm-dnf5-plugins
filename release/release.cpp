// Copyright Contributors to the RHSM DNF5 plugins project.
// SPDX-License-Identifier: GPL-3.0-only

#include "release.hpp"
#include "utils.hpp"

#include <dnf5/context.hpp>
#include <libdnf5/utils/bgettext/bgettext-mark-domain.h>

#include <iostream>

namespace dnf5 {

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
    cmd.set_description("Manage operating system release");

    auto show = parser.add_new_named_arg("show");
    show->set_long_name("show");
    show->set_description("show current release setting; default command");
    show->set_const_value("true");
    show->set_parse_hook_func([this](
                                  [[maybe_unused]] ArgumentParser::NamedArg * arg,
                                  [[maybe_unused]] const char * option,
                                  [[maybe_unused]] const char * value) {
        show_option = true;
        return true;
    });
    cmd.register_named_arg(show);

    auto list = parser.add_new_named_arg("list");
    list->set_long_name("list");
    list->set_description("list available releases");
    list->set_const_value("true");
    list->set_parse_hook_func([this](
                                  [[maybe_unused]] ArgumentParser::NamedArg * arg,
                                  [[maybe_unused]] const char * option,
                                  [[maybe_unused]] const char * value) {
        list_option = true;
        return true;
    });
    cmd.register_named_arg(list);

    auto set = parser.add_new_named_arg("set");
    set->set_long_name("set");
    set->set_has_value(true);
    set->set_arg_value_help("RELEASE");
    set->set_description("set the release for this system");
    set->set_parse_hook_func([this](
                                 [[maybe_unused]] ArgumentParser::NamedArg * arg,
                                 [[maybe_unused]] const char * option,
                                 const char * value) {
        set_option = std::string(value);
        return true;
    });
    cmd.register_named_arg(set);

    auto unset = parser.add_new_named_arg("unset");
    unset->set_long_name("unset");
    unset->set_description("unset the release for this system");
    unset->set_const_value("true");
    unset->set_parse_hook_func([this](
                                   [[maybe_unused]] ArgumentParser::NamedArg * arg,
                                   [[maybe_unused]] const char * option,
                                   [[maybe_unused]] const char * value) {
        unset_option = true;
        return true;
    });
    cmd.register_named_arg(unset);

    auto json = parser.add_new_named_arg("json");
    json->set_long_name("json");
    json->set_description("output in JSON format");
    json->set_const_value("true");
    json->set_parse_hook_func([this](
                                  [[maybe_unused]] ArgumentParser::NamedArg * arg,
                                  [[maybe_unused]] const char * option,
                                  [[maybe_unused]] const char * value) {
        json_option = true;
        return true;
    });
    cmd.register_named_arg(json);
}

void ReleaseCommand::configure() {
    // Release command does not require loading repos; it only reads local file.
    // Keep system repo loading minimal.
    auto & context = get_context();
    context.set_load_system_repo(false);
    context.set_load_available_repos(Context::LoadAvailableRepos::NONE);
}

void ReleaseCommand::run() {
    auto & ctx = get_context();

    // Mutual exclusion checks for future verbs
    int verb_count = 0;
    if (show_option) verb_count++;
    if (list_option) verb_count++;
    if (set_option.has_value()) verb_count++;
    if (unset_option) verb_count++;

    if (verb_count > 1) {
        throw libdnf5::cli::ArgumentParserError(
            M_("Only one of --show, --list, --set, --unset can be specified at a time"));
    }

    // Handle unimplemented verbs with clear error messages
    if (list_option) {
        throw libdnf5::cli::ArgumentParserError(
            M_("Option --list is not yet implemented. See CCT-1381."));
    }
    if (set_option.has_value()) {
        throw libdnf5::cli::ArgumentParserError(
            M_("Option --set is not yet implemented. See CCT-2059."));
    }
    if (unset_option) {
        throw libdnf5::cli::ArgumentParserError(
            M_("Option --unset is not yet implemented. See CCT-2059."));
    }

    // Default behaviour: --show when no verb is specified (per CCT-1675 AC)
    // So we proceed to show logic regardless of explicit --show or default.

    std::optional<std::string> release;
    try {
        release = release_utils::get_current_release();
    } catch (const std::exception & e) {
        // Log via context logger if available, but also rethrow as readable error
        // Logging is allowed only here (main plugin class via Command)
        auto logger = ctx.get_base().get_logger();
        logger->warning("Unable to determine release version: {}", e.what());
        throw libdnf5::RuntimeError(M_("Unable to determine release version: {}"), std::string(e.what()));
    }

    std::string output = release_utils::format_release_output(release, json_option);
    // Use context output stream for testability; fallback to stdout
    ctx.print_output(output + "\n");
}

}  // namespace dnf5
