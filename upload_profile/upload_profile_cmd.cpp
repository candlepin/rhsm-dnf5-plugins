#include "upload_profile_cmd.hpp"

#include <iostream>
#include <memory>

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

    // Add '--force-upload' option
    force_upload_option = dynamic_cast<libdnf5::OptionBool *>(
        parser.add_init_value(
            std::make_unique<libdnf5::OptionBool>(
                false)));
    auto force_upload = parser.add_new_named_arg("force-upload");
    force_upload->set_long_name("force-upload");
    force_upload->set_description("Force package profile upload");
    force_upload->set_const_value("true");
    force_upload->link_value(force_upload_option);

    // Add '--upload-async' option
    upload_async_option = dynamic_cast<libdnf5::OptionBool *>(
        parser.add_init_value(
            std::make_unique<libdnf5::OptionBool>(
                false)));
    auto upload_async = parser.add_new_named_arg("upload-async");
    upload_async->set_long_name("upload-async");
    upload_async->set_description("Upload profile asynchronously");
    upload_async->set_const_value("true");
    upload_async->link_value(upload_async_option);
}

void UploadProfileCommand::run() {
    // The behavior of the command is a simple hello world.
    std::cout << "Uploading profile" << std::endl;

    if (force_upload_option->get_value()) {
        std::cout << "force" << std::endl;
    }
}

}  // namespace dnf5//

