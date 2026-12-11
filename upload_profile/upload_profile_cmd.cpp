#include "upload_profile.hpp"
#include "upload_profile_cmd.hpp"

#include <iostream>
#include <memory>
#include <stdexcept>

#include <libdnf5/utils/bgettext/bgettext-lib.h>

namespace dnf5 {

void UploadProfileCommand::set_parent_command() {
    auto * parent_cmd = get_session().get_argument_parser().get_root_command();
    auto * this_cmd = get_argument_parser_command();
    parent_cmd->register_command(this_cmd);

    auto & group = parent_cmd->get_group("subcommands");
    group.register_argument(this_cmd);
}

void UploadProfileCommand::set_argument_parser() {
    auto & ctx = get_context();
    auto & parser = ctx.get_argument_parser();

    auto & this_cmd = *get_argument_parser_command();
    // Set a description that would be displayed in the second column of
    // the main help message.
    this_cmd.set_description("Upload combined profile to RHSM server (list of installed RPMs and enabled repositories)");

    // Add '--force' option (primary) and '--force-upload' alias for backward compatibility
    force_upload_option = dynamic_cast<libdnf5::OptionBool *>(
        parser.add_init_value(
            std::make_unique<libdnf5::OptionBool>(
                false)));
    const auto force = parser.add_new_named_arg("force");
    force->set_long_name("force");
    force->set_description("Force package profile upload");
    force->set_const_value("true");
    force->link_value(force_upload_option);
    this_cmd.register_named_arg(force);

    // This CLI option is here only for backward compatibility
    const auto force_upload = parser.add_new_named_arg("force-upload");
    force_upload->set_long_name("force-upload");
    force_upload->set_description("Alias for --force");
    force_upload->set_const_value("true");
    force_upload->link_value(force_upload_option);
    this_cmd.register_named_arg(force_upload);

    // Add '--async' option
    async_option = dynamic_cast<libdnf5::OptionBool *>(
        parser.add_init_value(
            std::make_unique<libdnf5::OptionBool>(
                false)));
    const auto async_arg = parser.add_new_named_arg("async");
    async_arg->set_long_name("async");
    async_arg->set_description("Upload profile asynchronously");
    async_arg->set_const_value("true");
    async_arg->link_value(async_option);
    this_cmd.register_named_arg(async_arg);
}

void UploadProfileCommand::run() {
    const bool force = force_upload_option->get_value();
    const bool async = async_option->get_value();

    try {
        send_profile(force, async);
        if (async) {
            std::cout << _("Profile upload started asynchronously") << std::endl;
        } else {
            std::cout << _("Profile uploaded successfully") << std::endl;
        }
    } catch (const std::runtime_error & e) {
        // DNF5 will display the exception message and set a non-zero exit
        // code.
        std::cerr << e.what() << std::endl;
        throw;
    }
}

}  // namespace dnf5//

