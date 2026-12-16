#include "Game.h"

#include <exception>
#include <utility>

#include "LifeFormat.h"

Game::Game(Universe universe, std::istream& in, std::ostream& out)
    : universe_(std::move(universe)),
      in_(in),
      out_(out) {}

void Game::run() {
    out_ << "Type \"help\" to see the list of commands.\n\n";
    renderer_.draw(universe_, out_);

    std::string line;

    while (!finished_) {
        out_ << "> " << std::flush;

        if (!std::getline(in_, line)) {
            break;
        }

        execute(CommandParser::parse(line));
    }
}

void Game::runOffline(int iterations, const std::string& outputFile) {
    universe_.tick(iterations);

    LifeWriter::writeFile(universe_, outputFile);

    out_ << "Calculated " << iterations
         << " iteration(s), universe saved to \""
         << outputFile << "\"\n";
}

std::string Game::helpText() {
    return "Commands:\n"
           "  tick [n], t [n]   calculate n iterations (default 1) and print the field\n"
           "  dump <filename>   save the universe to a file\n"
           "  help              show this help\n"
           "  exit              finish the game\n";
}

void Game::execute(const Command& command) {
    switch (command.type) {
        case CommandType::Empty:
            break;

        case CommandType::Tick:
            universe_.tick(command.ticks);
            renderer_.draw(universe_, out_);
            break;

        case CommandType::Dump:
            try {
                LifeWriter::writeFile(universe_, command.filename);
                out_ << "Universe saved to \""
                     << command.filename << "\"\n";
            } catch (const std::exception& e) {
                out_ << "Error: " << e.what() << '\n';
            }
            break;

        case CommandType::Help:
            out_ << helpText();
            break;

        case CommandType::Exit:
            finished_ = true;
            break;

        case CommandType::Invalid:
        case CommandType::Unknown:
            out_ << "Error: " << command.error
                 << "\n\n" << helpText();
            break;
    }
}