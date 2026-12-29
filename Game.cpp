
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

        std::unique_ptr<Command> command = CommandParser::parse(line);

        command->execute(*this);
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

void Game::commandTick(int ticks) {
    universe_.tick(ticks);
    renderer_.draw(universe_, out_);
}

void Game::commandDump(const std::string& filename) {
    try {
        LifeWriter::writeFile(universe_, filename);

        out_ << "Universe saved to \""
             << filename << "\"\n";
    } catch (const std::exception& e) {
        out_ << "Error: " << e.what() << '\n';
    }
}

void Game::commandHelp() {
    out_ << helpText();
}

void Game::commandExit() {
    finished_ = true;
}

void Game::commandError(const std::string& message) {
    out_ << "Error: " << message
         << "\n\n" << helpText();
}