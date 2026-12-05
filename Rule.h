#pragma once

#include <set>
#include <string>

class Rule {
public:
    static constexpr int kMaxNeighbors = 8;

    Rule();
    Rule(std::set<int> birth, std::set<int> survival);

    static Rule parse(const std::string& text);

    bool nextState(bool alive, int liveNeighbors) const;
    std::string toString() const;

    const std::set<int>& birth() const;
    const std::set<int>& survival() const;

    bool operator==(const Rule& other) const;
    bool operator!=(const Rule& other) const;

private:
    std::set<int> birth_;
    std::set<int> survival_;
};