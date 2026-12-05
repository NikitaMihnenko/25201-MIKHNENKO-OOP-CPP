#include "Rule.h"

#include <stdexcept>
#include <utility>

namespace {

void validate(const std::set<int>& counts, const char* name) {
    for (int n : counts) {
        if (n < 0 || n > Rule::kMaxNeighbors) {
            throw std::invalid_argument(std::string(name) +
                                        ": neighbor count must be in range 0..8, got " +
                                        std::to_string(n));
        }
    }
}

}  // namespace

Rule::Rule() : Rule({3}, {2, 3}) {}

Rule::Rule(std::set<int> birth, std::set<int> survival)
    : birth_(std::move(birth)), survival_(std::move(survival)) {
    validate(birth_, "birth");
    validate(survival_, "survival");
}

Rule Rule::parse(const std::string& text) {
    const auto slash = text.find('/');
    if (text.empty() || text[0] != 'B' || slash == std::string::npos ||
        slash + 1 >= text.size() || text[slash + 1] != 'S') {
        throw std::invalid_argument("Rule must look like Bx/Sy (for example B3/S23), got \"" +
                                    text + "\"");
    }

    auto readDigits = [&](size_t from, size_t to) {
        std::set<int> result;
        for (size_t i = from; i < to; ++i) {
            if (text[i] < '0' || text[i] > '8') {
                throw std::invalid_argument(std::string("Unexpected character '") + text[i] +
                                            "' in rule \"" + text +
                                            "\": only digits 0..8 are allowed");
            }
            result.insert(text[i] - '0');
        }
        return result;
    };

    std::set<int> birth = readDigits(1, slash);
    std::set<int> survival = readDigits(slash + 2, text.size());
    return Rule(std::move(birth), std::move(survival));
}

bool Rule::nextState(bool alive, int liveNeighbors) const {
    const std::set<int>& needed = alive ? survival_ : birth_;
    return needed.count(liveNeighbors) > 0;
}

std::string Rule::toString() const {
    std::string result = "B";
    for (int n : birth_) {
        result += static_cast<char>('0' + n);
    }
    result += "/S";
    for (int n : survival_) {
        result += static_cast<char>('0' + n);
    }
    return result;
}

const std::set<int>& Rule::birth() const { return birth_; }

const std::set<int>& Rule::survival() const { return survival_; }

bool Rule::operator==(const Rule& other) const {
    return birth_ == other.birth_ && survival_ == other.survival_;
}

bool Rule::operator!=(const Rule& other) const { return !(*this == other); }