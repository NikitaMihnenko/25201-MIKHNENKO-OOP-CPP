#pragma once

#include <vector>

class Field {
public:
    Field(int width, int height);

    int width() const;
    int height() const;

    bool get(int x, int y) const;
    void set(int x, int y, bool alive);

    int countNeighbors(int x, int y) const;
    int liveCount() const;

    bool operator==(const Field& other) const;
    bool operator!=(const Field& other) const;

private:
    void checkBounds(int x, int y) const;
    static int wrap(int value, int size);

    int width_;
    int height_;
    std::vector<char> cells_;
};