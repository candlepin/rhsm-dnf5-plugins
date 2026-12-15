// Copyright Contributors to the RHSM DNF5 plugins project.
// SPDX-License-Identifier: GPL-3.0-only

#include "utils.hpp"

#include <fstream>
#include <stdexcept>
#include <string>

namespace release_utils {

std::string trim(const std::string & input) {
    std::string_view sv = input;
    const auto start = sv.find_first_not_of(" \t\n\r");
    if (start == std::string_view::npos) {
        return std::string();
    }
    sv.remove_prefix(start);
    const auto end = sv.find_last_not_of(" \t\n\r");
    sv.remove_suffix(sv.size() - (end + 1));
    return std::string(sv);
}

std::optional<std::string> get_current_release(const std::filesystem::path & releasever_file) {
    namespace fs = std::filesystem;

    if (!fs::exists(releasever_file)) {
        return std::nullopt;
    }

    std::ifstream file(releasever_file);
    if (!file.is_open()) {
        throw std::runtime_error("could not open file: " + releasever_file.string());
    }

    std::string content;
    std::getline(file, content);
    if (file.bad()) {
        throw std::runtime_error("read error on " + releasever_file.string());
    }

    std::string trimmed = trim(content);
    if (trimmed.empty()) {
        return std::nullopt;
    }

    return trimmed;
}

std::string format_release_output(const std::optional<std::string> & release, bool json_format) {
    if (json_format) {
        if (release.has_value()) {
            // Robust JSON escaping for control chars and specials
            std::string escaped;
            escaped.reserve(release->size());
            for (char ch : *release) {
                unsigned char c = static_cast<unsigned char>(ch);
                switch (c) {
                    case '\\':
                        escaped += "\\\\";
                        break;
                    case '"':
                        escaped += "\\\"";
                        break;
                    case '\b':
                        escaped += "\\b";
                        break;
                    case '\f':
                        escaped += "\\f";
                        break;
                    case '\n':
                        escaped += "\\n";
                        break;
                    case '\r':
                        escaped += "\\r";
                        break;
                    case '\t':
                        escaped += "\\t";
                        break;
                    default:
                        if (c < 0x20) {
                            char buf[7];
                            std::snprintf(buf, sizeof(buf), "\\u%04x", c);
                            escaped += buf;
                        } else {
                            escaped.push_back(static_cast<char>(c));
                        }
                        break;
                }
            }
            return "{\"release\":\"" + escaped + "\"}";
        } else {
            return "{\"release\":null}";
        }
    } else {
        if (release.has_value()) {
            return "Release: " + *release;
        } else {
            return "Release not set";
        }
    }
}

}  // namespace release_utils
