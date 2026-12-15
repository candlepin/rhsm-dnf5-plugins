#ifndef RHSM_DNF5_PLUGINS_RELEASE_HPP
#define RHSM_DNF5_PLUGINS_RELEASE_HPP

#include <dnf5/context.hpp>

#include <libdnf5/conf/option_bool.hpp>

class ReleaseCommand : public dnf5::Command {
public:
    explicit ReleaseCommand(dnf5::Context & context) : Command(context, "release") {}

    void set_parent_command() override;
    void set_argument_parser() override;
    void run() override;

private:
    libdnf5::OptionBool * show_option{nullptr};
    libdnf5::OptionBool * json_option{nullptr};
};

#endif
