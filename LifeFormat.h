#pragma once

#include <istream>
#include <ostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "Universe.h"

class LifeFormatError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

struct LifeParseResult {
    Universe universe;
    std::vector<std::string> warnings;
};

class LifeReader {
public:
    static constexpr int kDefaultWidth = 40;
    static constexpr int kDefaultHeight = 20;

    static LifeParseResult read(std::istream& in);
    static LifeParseResult readFile(const std::string& path);
};

class LifeWriter {
public:
    static void write(const Universe& universe, std::ostream& out);
    static void writeFile(const Universe& universe, const std::string& path);
};