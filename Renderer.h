#pragma once

#include <ostream>

#include "Universe.h"

class Renderer {
public:
    explicit Renderer(char aliveChar = '#', char deadChar = '.');

    void draw(const Universe& universe, std::ostream& out) const;

private:
    char alive_;
    char dead_;
};