#pragma once

#include <string>

#include "Field.h"
#include "Rule.h"

class Universe {
public:
    Universe(std::string name, Rule rule, Field field);

    void tick(int n = 1);

    const std::string& name() const;
    const Rule& rule() const;
    const Field& field() const;
    int iteration() const;

private:
    void step();
    int countNeighbors(int x, int y) const;

    std::string name_;
    Rule rule_;
    Field field_;
    int iteration_ = 0;
};