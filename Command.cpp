
#include "Command.h"

#include <charconv>
#include <sstream>
#include <system_error>
#include <utility>

#include "Game.h"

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

} // namespace

// EmptyCommand

CommandType EmptyCommand::type() const {
    return CommandType::Empty;
}

void EmptyCommand::execute(Game& game) const {
    (void)game;
}

// TickCommand

TickCommand::TickCommand(int ticks)
    : ticks_(ticks) {}

CommandType TickCommand::type() const {
    return CommandType::Tick;
}

void TickCommand::execute(Game& game) const {
    game.commandTick(ticks_);
}

// DumpCommand

DumpCommand::DumpCommand(std::string filename)
    : filename_(std::move(filename)) {}

CommandType DumpCommand::type() const {
    return CommandType::Dump;
}

void DumpCommand::execute(Game& game) const {
    game.commandDump(filename_);
}

// HelpCommand

CommandType HelpCommand::type() const {
    return CommandType::Help;
}

void HelpCommand::execute(Game& game) const {
    game.commandHelp();
}

// ExitCommand

CommandType ExitCommand::type() const {
    return CommandType::Exit;
}

void ExitCommand::execute(Game& game) const {
    game.commandExit();
}

// ErrorCommand

ErrorCommand::ErrorCommand(CommandType type, std::string message)
    : type_(type), message_(std::move(message)) {}

CommandType ErrorCommand::type() const {
    return type_;
}

void ErrorCommand::execute(Game& game) const {
    game.commandError(message_);
}

// CommandParser

std::unique_ptr<Command> CommandParser::parse(const std::string& line) {
    std::istringstream iss(line);

    std::string word;

    if (!(iss >> word)) {
        return std::make_unique<EmptyCommand>();
    }

    std::string arg;
    std::string extra;

    if (word == "tick" || word == "t") {
        int ticks = 1;

        if (iss >> arg) {
            if (!parsePositiveInt(arg, ticks)) {
                return std::make_unique<ErrorCommand>(
                    CommandType::Invalid,
                    "\"" + word + "\" expects a positive integer, got \"" + arg + "\""
                );
            }

            if (iss >> extra) {
                return std::make_unique<ErrorCommand>(
                    CommandType::Invalid,
                    "\"" + word + "\" takes at most one argument"
                );
            }
        }

        return std::make_unique<TickCommand>(ticks);
    }

    if (word == "dump") {
        if (!(iss >> arg)) {
            return std::make_unique<ErrorCommand>(
                CommandType::Invalid,
                "\"dump\" needs a file name: dump <filename>"
            );
        }

        if (iss >> extra) {
            return std::make_unique<ErrorCommand>(
                CommandType::Invalid,
                "\"dump\" takes exactly one argument"
            );
        }

        return std::make_unique<DumpCommand>(arg);
    }

    if (word == "help" || word == "exit") {
        if (iss >> extra) {
            return std::make_unique<ErrorCommand>(
                CommandType::Invalid,
                "\"" + word + "\" takes no arguments"
            );
        }

        if (word == "help") {
            return std::make_unique<HelpCommand>();
        }

        return std::make_unique<ExitCommand>();
    }

    return std::make_unique<ErrorCommand>(
        CommandType::Unknown,
        "Unknown command \"" + word + "\""
    );
}
