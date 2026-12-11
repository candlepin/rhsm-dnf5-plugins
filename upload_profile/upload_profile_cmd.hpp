#ifndef DNF5_COMMANDS_UPLOAD_PROFILE_HPP
#define DNF5_COMMANDS_UPLOAD_PROFILE_HPP

#include <dnf5/context.hpp>
#include <libdnf5-cli/session.hpp>

namespace dnf5 {

// This is the definition of a command called `upload-profile` with two options:
// --force and --sync.
class UploadProfileCommand : public Command {
public:
    // The command name is set directly in the constructor.
    explicit UploadProfileCommand(Context & context) : Command(context, "upload-profile") {}

    // This method needs to be overridden to register the command with
    // the dnf5 command-line parser, and place the command in one of
    // the standard command groups.
    void set_parent_command() override;

    // This method needs to be overridden to define the structure of the
    // command such as description and options.
    void set_argument_parser() override;

    // This method needs to be overridden to run the command.
    void run() override;
private:
    // CLI options
    libdnf5::OptionBool * force_upload_option{nullptr};
    libdnf5::OptionBool * async_option{nullptr};
};

}  // namespace dnf5

#endif  // DNF5_COMMANDS_UPLOAD_PROFILE_HPP