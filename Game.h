
#pragma once

#include <istream>
#include <ostream>
#include <string>

#include "Command.h"
#include "Renderer.h"
#include "Universe.h"

class Game {
public:
    Game(Universe universe, std::istream& in, std::ostream& out);

    void run();
    void runOffline(int iterations, const std::string& outputFile);

    static std::string helpText();

    void commandTick(int ticks);
    void commandDump(const std::string& filename);
    void commandHelp();
    void commandExit();
    void commandError(const std::string& message);

private:
    Universe universe_;
    Renderer renderer_;
    std::istream& in_;
    std::ostream& out_;
    bool finished_ = false;
};