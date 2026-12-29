
#pragma once

#include <memory>
#include <string>

class Game;

enum class CommandType {
    Empty,
    Tick,
    Dump,
    Help,
    Exit,
    Invalid,
    Unknown
};

class Command {
public:
    virtual ~Command() = default;

    virtual CommandType type() const = 0;
    virtual void execute(Game& game) const = 0;
};

class EmptyCommand : public Command {
public:
    CommandType type() const override;
    void execute(Game& game) const override;
};

class TickCommand : public Command {
public:
    explicit TickCommand(int ticks);

    CommandType type() const override;
    void execute(Game& game) const override;

    int ticks() const {
        return ticks_;
    }

private:
    int ticks_;
};

class DumpCommand : public Command {
public:
    explicit DumpCommand(std::string filename);

    CommandType type() const override;
    void execute(Game& game) const override;

    const std::string& filename() const {
        return filename_;
    }

private:
    std::string filename_;
};

class HelpCommand : public Command {
public:
    CommandType type() const override;
    void execute(Game& game) const override;
};

class ExitCommand : public Command {
public:
    CommandType type() const override;
    void execute(Game& game) const override;
};

class ErrorCommand : public Command {
public:
    ErrorCommand(CommandType type, std::string message);

    CommandType type() const override;
    void execute(Game& game) const override;

    const std::string& error() const {
        return message_;
    }

private:
    CommandType type_;
    std::string message_;
};

class CommandParser {
public:
    static std::unique_ptr<Command> parse(const std::string& line);
};
