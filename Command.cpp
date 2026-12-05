#include "Command.h"

#include <charconv>
#include <sstream>
#include <system_error>

namespace {

bool parsePositiveInt(const std::string& text, int& value) {
    int result = 0;
    const char* begin = text.data();
    const char* end = text.data() + text.size();
    const auto [ptr, ec] = std::from_chars(begin, end, result);
    if (ec != std::errc() || ptr != end || result <= 0) {
        return false;
    }
    value = result;
    return true;
}

Command makeError(CommandType type, const std::string& message) {
    Command cmd;
    cmd.type = type;
    cmd.error = message;
    return cmd;
}

}  // namespace

Command CommandParser::parse(const std::string& line) {
    std::istringstream iss(line);
    std::string word;
    if (!(iss >> word)) {
        return Command{};
    }

    std::string arg;
    std::string extra;

    if (word == "tick" || word == "t") {
        Command cmd;
        cmd.type = CommandType::Tick;
        if (iss >> arg) {
            if (!parsePositiveInt(arg, cmd.ticks)) {
                return makeError(CommandType::Invalid,
                                 "\"" + word + "\" expects a positive integer, got \"" + arg + "\"");
            }
            if (iss >> extra) {
                return makeError(CommandType::Invalid, "\"" + word + "\" takes at most one argument");
            }
        }
        return cmd;
    }

    if (word == "dump") {
        if (!(iss >> arg)) {
            return makeError(CommandType::Invalid, "\"dump\" needs a file name: dump <filename>");
        }
        if (iss >> extra) {
            return makeError(CommandType::Invalid, "\"dump\" takes exactly one argument");
        }
        Command cmd;
        cmd.type = CommandType::Dump;
        cmd.filename = arg;
        return cmd;
    }

    if (word == "help" || word == "exit") {
        if (iss >> extra) {
            return makeError(CommandType::Invalid, "\"" + word + "\" takes no arguments");
        }
        Command cmd;
        cmd.type = (word == "help") ? CommandType::Help : CommandType::Exit;
        return cmd;
    }

    return makeError(CommandType::Unknown, "Unknown command \"" + word + "\"");
}