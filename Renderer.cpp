#include "Renderer.h"

Renderer::Renderer(char aliveChar, char deadChar) : alive_(aliveChar), dead_(deadChar) {}

void Renderer::draw(const Universe& universe, std::ostream& out) const {
    out << "Universe: " << universe.name() << '\n';
    out << "Rule: " << universe.rule().toString() << '\n';
    out << "Iteration: " << universe.iteration() << '\n';

    const Field& field = universe.field();
    for (int y = 0; y < field.height(); ++y) {
        for (int x = 0; x < field.width(); ++x) {
            out << (field.get(x, y) ? alive_ : dead_);
        }
        out << '\n';
    }
}