#include "Field.h"

#include <algorithm>
#include <stdexcept>
#include <string>

Field::Field(int width, int height) : width_(width), height_(height) {
    if (width <= 0 || height <= 0) {
        throw std::invalid_argument("Field size must be positive, got " + std::to_string(width) +
                                    "x" + std::to_string(height));
    }
    cells_.assign(static_cast<size_t>(width) * static_cast<size_t>(height), 0);
}

int Field::width() const { return width_; }

int Field::height() const { return height_; }

bool Field::get(int x, int y) const {
    checkBounds(x, y);
    return cells_[static_cast<size_t>(y) * width_ + x] != 0;
}

void Field::set(int x, int y, bool alive) {
    checkBounds(x, y);
    cells_[static_cast<size_t>(y) * width_ + x] = alive ? 1 : 0;
}

int Field::countNeighbors(int x, int y) const {
    checkBounds(x, y);
    int count = 0;
    for (int dy = -1; dy <= 1; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
            if (dx == 0 && dy == 0) {
                continue;
            }
            const int nx = wrap(x + dx, width_);
            const int ny = wrap(y + dy, height_);
            if (cells_[static_cast<size_t>(ny) * width_ + nx] != 0) {
                ++count;
            }
        }
    }
    return count;
}

int Field::liveCount() const {
    return static_cast<int>(std::count(cells_.begin(), cells_.end(), static_cast<char>(1)));
}

bool Field::operator==(const Field& other) const {
    return width_ == other.width_ && height_ == other.height_ && cells_ == other.cells_;
}

bool Field::operator!=(const Field& other) const { return !(*this == other); }

void Field::checkBounds(int x, int y) const {
    if (x < 0 || x >= width_ || y < 0 || y >= height_) {
        throw std::out_of_range("Cell (" + std::to_string(x) + ", " + std::to_string(y) +
                                ") is outside the " + std::to_string(width_) + "x" +
                                std::to_string(height_) + " field");
    }
}

int Field::wrap(int value, int size) { return (value % size + size) % size; }