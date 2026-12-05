#include "Universe.h"

#include <stdexcept>
#include <utility>

Universe::Universe(std::string name, Rule rule, Field field)
    : name_(std::move(name)), rule_(std::move(rule)), field_(std::move(field)) {}

void Universe::tick(int n) {
    if (n < 0) {
        throw std::invalid_argument("Number of iterations must not be negative");
    }
    for (int i = 0; i < n; ++i) {
        step();
    }
}

const std::string& Universe::name() const { return name_; }

const Rule& Universe::rule() const { return rule_; }

const Field& Universe::field() const { return field_; }

int Universe::iteration() const { return iteration_; }

void Universe::step() {
    Field next(field_.width(), field_.height());
    for (int y = 0; y < field_.height(); ++y) {
        for (int x = 0; x < field_.width(); ++x) {
            const bool alive = field_.get(x, y);
            const int neighbors = field_.countNeighbors(x, y);
            next.set(x, y, rule_.nextState(alive, neighbors));
        }
    }
    field_ = std::move(next);
    ++iteration_;
}