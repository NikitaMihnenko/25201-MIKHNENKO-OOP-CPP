#include "LifeFormat.h"

#include <cctype>
#include <fstream>
#include <sstream>
#include <utility>

namespace {

std::string trim(const std::string& s) {
    size_t begin = 0;
    size_t end = s.size();
    while (begin < end && std::isspace(static_cast<unsigned char>(s[begin]))) {
        ++begin;
    }
    while (end > begin && std::isspace(static_cast<unsigned char>(s[end - 1]))) {
        --end;
    }
    return s.substr(begin, end - begin);
}

bool hasTag(const std::string& line, char tag) {
    return line.size() >= 2 && line[0] == '#' && line[1] == tag &&
           (line.size() == 2 || std::isspace(static_cast<unsigned char>(line[2])));
}

std::string lineError(int lineNo, const std::string& message) {
    return "Line " + std::to_string(lineNo) + ": " + message;
}

struct Cell {
    int lineNo;
    int x;
    int y;
};

}  // namespace

LifeParseResult LifeReader::read(std::istream& in) {
    std::vector<std::string> warnings;
    std::string line;
    int lineNo = 0;

    if (!std::getline(in, line)) {
        throw LifeFormatError("File is empty, expected header \"#Life 1.06\"");
    }
    ++lineNo;
    if (trim(line) != "#Life 1.06") {
        throw LifeFormatError(lineError(lineNo, "expected header \"#Life 1.06\", got \"" +
                                                    trim(line) + "\""));
    }

    std::string name;
    bool hasName = false;
    Rule rule;
    bool hasRule = false;
    int width = kDefaultWidth;
    int height = kDefaultHeight;
    bool hasSize = false;
    std::vector<Cell> cells;

    while (std::getline(in, line)) {
        ++lineNo;
        line = trim(line);
        if (line.empty()) {
            continue;
        }

        if (hasTag(line, 'N')) {
            if (hasName) {
                warnings.push_back(lineError(lineNo, "universe name is given more than once, "
                                                     "the first one is used"));
            } else {
                name = trim(line.substr(2));
                hasName = !name.empty();
            }
        } else if (hasTag(line, 'R')) {
            if (hasRule) {
                warnings.push_back(lineError(lineNo, "rule is given more than once, "
                                                     "the first one is used"));
                continue;
            }
            try {
                rule = Rule::parse(trim(line.substr(2)));
            } catch (const std::invalid_argument& e) {
                throw LifeFormatError(lineError(lineNo, e.what()));
            }
            hasRule = true;
        } else if (hasTag(line, 'S')) {
            std::istringstream iss(line.substr(2));
            int w = 0;
            int h = 0;
            std::string extra;
            if (!(iss >> w >> h) || (iss >> extra) || w <= 0 || h <= 0) {
                throw LifeFormatError(lineError(
                    lineNo, "field size must look like \"#S width height\" with positive numbers"));
            }
            width = w;
            height = h;
            hasSize = true;
        } else if (line[0] == '#') {
            continue;
        } else {
            std::istringstream iss(line);
            int x = 0;
            int y = 0;
            std::string extra;
            if (!(iss >> x >> y) || (iss >> extra)) {
                throw LifeFormatError(lineError(
                    lineNo, "expected cell coordinates \"x y\", got \"" + line + "\""));
            }
            cells.push_back({lineNo, x, y});
        }
    }

    if (!hasName) {
        name = "Unnamed";
        warnings.push_back("Universe name (#N) is missing, using \"Unnamed\"");
    }
    if (!hasRule) {
        rule = Rule();
        warnings.push_back("Rule (#R) is missing, using B3/S23");
    }
    if (!hasSize) {
        warnings.push_back("Field size (#S width height) is missing, using " +
                           std::to_string(kDefaultWidth) + "x" + std::to_string(kDefaultHeight));
    }

    Field field(width, height);
    for (const Cell& cell : cells) {
        if (cell.x < 0 || cell.x >= width || cell.y < 0 || cell.y >= height) {
            warnings.push_back(lineError(cell.lineNo,
                                         "cell (" + std::to_string(cell.x) + ", " +
                                             std::to_string(cell.y) + ") is outside the " +
                                             std::to_string(width) + "x" +
                                             std::to_string(height) + " field, skipped"));
        } else if (field.get(cell.x, cell.y)) {
            warnings.push_back(lineError(cell.lineNo,
                                         "cell (" + std::to_string(cell.x) + ", " +
                                             std::to_string(cell.y) + ") is listed twice"));
        } else {
            field.set(cell.x, cell.y, true);
        }
    }

    return LifeParseResult{Universe(std::move(name), std::move(rule), std::move(field)),
                           std::move(warnings)};
}

LifeParseResult LifeReader::readFile(const std::string& path) {
    std::ifstream in(path);
    if (!in) {
        throw LifeFormatError("Cannot open file \"" + path + "\" for reading");
    }
    return read(in);
}

void LifeWriter::write(const Universe& universe, std::ostream& out) {
    const Field& field = universe.field();
    out << "#Life 1.06\n";
    out << "#N " << universe.name() << '\n';
    out << "#R " << universe.rule().toString() << '\n';
    out << "#S " << field.width() << ' ' << field.height() << '\n';
    for (int y = 0; y < field.height(); ++y) {
        for (int x = 0; x < field.width(); ++x) {
            if (field.get(x, y)) {
                out << x << ' ' << y << '\n';
            }
        }
    }
}

void LifeWriter::writeFile(const Universe& universe, const std::string& path) {
    std::ofstream out(path);
    if (!out) {
        throw LifeFormatError("Cannot open file \"" + path + "\" for writing");
    }
    write(universe, out);
    out.flush();
    if (!out) {
        throw LifeFormatError("Failed to write to file \"" + path + "\"");
    }
}