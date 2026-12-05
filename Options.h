#pragma once

#include <optional>
#include <string>
#include <vector>

struct Options {
    std::string inputFile;
    std::optional<int> iterations;
    std::string outputFile;
    bool showHelp = false;

    bool isOffline() const { return iterations.has_value(); }
};

class OptionsParser {
public:
    static Options parse(const std::vector<std::string>& args);
    static std::string usage(const std::string& program);
};