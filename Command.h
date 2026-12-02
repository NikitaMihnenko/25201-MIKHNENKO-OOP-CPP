#pragma once

#include <string>

enum class CommandType { Empty, Tick, Dump, Help, Exit, Invalid, Unknown };

struct Command {
    CommandType type = CommandType::Empty;
    int ticks = 1;
    std::string filename;
    std::string error;
};

class CommandParser {
public:
    static Command parse(const std::string& line);
};