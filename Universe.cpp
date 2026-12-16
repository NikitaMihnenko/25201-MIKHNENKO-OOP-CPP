#include "Universe.h"

#include <stdexcept>
#include <utility>

namespace {

    int wrap(int value, int size) {
        return (value % size + size) % size;
    }

}

Universe::Universe(std::string name, Rule rule, Field field)
    : name_(std::move(name)),
      rule_(std::move(rule)),
      field_(std::move(field)) {}

void Universe::tick(int n) {
    if (n < 0) {
        throw std::invalid_argument(
            "Number of iterations must not be negative"
        );
    }

    for (int i = 0; i < n; ++i) {
        step();
    }
}

const std::string& Universe::name() const {
    return name_;
}

const Rule& Universe::rule() const {
    return rule_;
}

const Field& Universe::field() const {
    return field_;
}

int Universe::iteration() const {
    return iteration_;
}

int Universe::countNeighbors(int x, int y) const {
    int count = 0;

    for (int dy = -1; dy <= 1; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
            if (dx == 0 && dy == 0) {
                continue;
            }

            const int nx = wrap(x + dx, field_.width());
            const int ny = wrap(y + dy, field_.height());

            if (field_.get(nx, ny)) {
                ++count;
            }
        }
    }

    return count;
}

void Universe::step() {
    Field next(field_.width(), field_.height());

    for (int y = 0; y < field_.height(); ++y) {
        for (int x = 0; x < field_.width(); ++x) {
            const bool alive = field_.get(x, y);
            const int neighbors = countNeighbors(x, y);

            next.set(
                x,
                y,
                rule_.nextState(alive, neighbors)
            );
        }
    }

    field_ = std::move(next);
    ++iteration_;
}