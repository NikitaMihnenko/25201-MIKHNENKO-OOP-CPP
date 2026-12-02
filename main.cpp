#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "Game.h"
#include "LifeFormat.h"
#include "Options.h"
#include "Presets.h"

namespace {

    Universe loadUniverse(const Options& options) {
        if (options.inputFile.empty()) {
            return Presets::defaultUniverse();
        }
        LifeParseResult result = LifeReader::readFile(options.inputFile);
        for (const std::string& warning : result.warnings) {
            std::cerr << "Warning: " << warning << '\n';
        }
        return std::move(result.universe);
    }

}  // namespace

int main(int argc, char* argv[]) {
    const std::string program = argc > 0 ? argv[0] : "life";

    try {
        const std::vector<std::string> args(argv + 1, argv + argc);
        const Options options = OptionsParser::parse(args);

        if (options.showHelp) {
            std::cout << OptionsParser::usage(program);
            return 0;
        }

        Universe universe = loadUniverse(options);

        if (options.isOffline()) {
            universe.tick(*options.iterations);
            LifeWriter::writeFile(universe, options.outputFile);
            std::cout << "Calculated " << *options.iterations << " iteration(s), universe saved to \""
                      << options.outputFile << "\"\n";
        } else {
            Game game(std::move(universe), std::cin, std::cout);
            game.run();
        }
    } catch (const std::invalid_argument& e) {
        std::cerr << "Error: " << e.what() << "\n\n" << OptionsParser::usage(program);
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }
    return 0;
}