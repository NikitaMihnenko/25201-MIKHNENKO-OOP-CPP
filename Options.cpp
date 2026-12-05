#include "Options.h"

#include <charconv>
#include <stdexcept>
#include <system_error>

namespace {

bool startsWith(const std::string& s, const std::string& prefix) {
    return s.compare(0, prefix.size(), prefix) == 0;
}

int parseIterations(const std::string& text) {
    int value = 0;
    const char* begin = text.data();
    const char* end = text.data() + text.size();
    const auto [ptr, ec] = std::from_chars(begin, end, value);
    if (text.empty() || ec != std::errc() || ptr != end || value < 0) {
        throw std::invalid_argument("Number of iterations must be a non-negative integer, got \"" +
                                    text + "\"");
    }
    return value;
}

}  // namespace

Options OptionsParser::parse(const std::vector<std::string>& args) {
    Options options;

    for (size_t i = 0; i < args.size(); ++i) {
        const std::string& arg = args[i];

        auto nextValue = [&]() -> const std::string& {
            if (i + 1 >= args.size()) {
                throw std::invalid_argument("Option " + arg + " requires a value");
            }
            return args[++i];
        };

        if (arg == "-h" || arg == "--help") {
            options.showHelp = true;
        } else if (arg == "-i") {
            options.iterations = parseIterations(nextValue());
        } else if (startsWith(arg, "--iterations=")) {
            options.iterations = parseIterations(arg.substr(13));
        } else if (arg == "-o") {
            options.outputFile = nextValue();
        } else if (startsWith(arg, "--output=")) {
            options.outputFile = arg.substr(9);
        } else if (!arg.empty() && arg[0] == '-') {
            throw std::invalid_argument("Unknown option \"" + arg + "\"");
        } else {
            if (!options.inputFile.empty()) {
                throw std::invalid_argument("Only one input file is allowed, got \"" +
                                            options.inputFile + "\" and \"" + arg + "\"");
            }
            options.inputFile = arg;
        }
    }

    if (options.showHelp) {
        return options;
    }

    if (options.iterations.has_value()) {
        if (options.inputFile.empty()) {
            throw std::invalid_argument("Offline mode (-i) needs an input file");
        }
        if (options.outputFile.empty()) {
            throw std::invalid_argument("Offline mode (-i) needs an output file (-o)");
        }
    } else if (!options.outputFile.empty()) {
        throw std::invalid_argument("Option -o can only be used together with -i");
    }

    return options;
}

std::string OptionsParser::usage(const std::string& program) {
    return "Usage:\n"
           "  " + program + "                         play on a built-in example universe\n"
           "  " + program + " <file>                  play on the universe loaded from <file>\n"
           "  " + program + " <file> -i N -o <out>    offline mode: calculate N iterations\n"
           "                                   and save the universe to <out>\n"
           "Options:\n"
           "  -i N, --iterations=N    number of iterations (offline mode)\n"
           "  -o FILE, --output=FILE  output file (offline mode)\n"
           "  -h, --help              show this help\n";
}