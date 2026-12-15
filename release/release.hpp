// Copyright Contributors to the RHSM DNF5 plugins project.
// SPDX-License-Identifier: GPL-3.0-only

#ifndef RHSM_DNF5_PLUGINS_RELEASE_RELEASE_HPP
#define RHSM_DNF5_PLUGINS_RELEASE_RELEASE_HPP

#include <dnf5/context.hpp>

#include <optional>
#include <string>

namespace dnf5 {

class ReleaseCommand : public Command {
public:
    explicit ReleaseCommand(Context & context) : Command(context, "release") {}
    void set_parent_command() override;
    void set_argument_parser() override;
    void configure() override;
    void run() override;

private:
    bool show_option{false};
    bool json_option{false};

    // Future verbs (CCT-1381, CCT-2059) — parsed but not yet implemented.
    // Keeping them here documents the full CLI grammar and allows graceful
    // error messages when unimplemented verbs are invoked.
    bool list_option{false};
    bool unset_option{false};
    std::optional<std::string> set_option{std::nullopt};
};

}  // namespace dnf5

#endif  // RHSM_DNF5_PLUGINS_RELEASE_RELEASE_HPP
