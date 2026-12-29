
#include <gtest/gtest.h>

#include <cstdio>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "Command.h"
#include "Field.h"
#include "Game.h"
#include "LifeFormat.h"
#include "Options.h"
#include "Presets.h"
#include "Rule.h"
#include "Universe.h"

namespace {

using Cells = std::vector<std::pair<int, int>>;

Field makeField(int w, int h, const Cells& alive) {
    Field field(w, h);

    for (const auto& cell : alive) {
        field.set(cell.first, cell.second, true);
    }

    return field;
}

bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

LifeParseResult readText(const std::string& text) {
    std::istringstream in(text);
    return LifeReader::read(in);
}

} // namespace


TEST(Rule, ParsesAndPrints) {
    const Rule rule = Rule::parse("B36/S23");

    EXPECT_EQ(rule.birth(), (std::set<int>{3, 6}));
    EXPECT_EQ(rule.survival(), (std::set<int>{2, 3}));
    EXPECT_EQ(rule.toString(), "B36/S23");

    EXPECT_EQ(Rule().toString(), "B3/S23");
    EXPECT_TRUE(Rule::parse("B2/S").survival().empty());
}

TEST(Rule, RejectsInvalidText) {
    for (const char* text : {
        "", "B3", "3/23", "B3S23", "B9/S23", "B3/S2x"
    }) {
        EXPECT_THROW(Rule::parse(text), std::invalid_argument) << text;
    }
}

TEST(Rule, NextState) {
    const Rule rule = Rule::parse("B3/S23");

    EXPECT_TRUE(rule.nextState(false, 3));
    EXPECT_FALSE(rule.nextState(false, 2));

    EXPECT_TRUE(rule.nextState(true, 2));
    EXPECT_TRUE(rule.nextState(true, 3));

    EXPECT_FALSE(rule.nextState(true, 1));
    EXPECT_FALSE(rule.nextState(true, 4));
}


TEST(Field, SetGetAndBounds) {
    Field field(4, 3);

    EXPECT_FALSE(field.get(2, 1));

    field.set(2, 1, true);

    EXPECT_TRUE(field.get(2, 1));
    EXPECT_EQ(field.liveCount(), 1);

    EXPECT_THROW(field.get(4, 0), std::out_of_range);
    EXPECT_THROW(field.set(0, -1, true), std::out_of_range);
    EXPECT_THROW(Field(0, 5), std::invalid_argument);
}


TEST(Universe, CountsNeighborsAcrossEdges) {
    Field field = makeField(5, 4, {
        {4, 3},
        {4, 0},
        {0, 3}
    });

    Universe universe("torus", Rule::parse("B3/S"), field);

    universe.tick();

    EXPECT_TRUE(universe.field().get(0, 0));
}

TEST(Universe, BlockIsStable) {
    const Field start = makeField(6, 6, {
        {1, 1}, {2, 1},
        {1, 2}, {2, 2}
    });

    Universe universe("block", Rule(), start);

    universe.tick(5);

    EXPECT_TRUE(universe.field() == start);
}

TEST(Universe, BlinkerOscillates) {
    Universe universe("blinker", Rule(), makeField(5, 5, {
        {1, 2}, {2, 2}, {3, 2}
    }));

    universe.tick();

    EXPECT_TRUE(universe.field() == makeField(5, 5, {
        {2, 1}, {2, 2}, {2, 3}
    }));

    universe.tick();

    EXPECT_TRUE(universe.field() == makeField(5, 5, {
        {1, 2}, {2, 2}, {3, 2}
    }));
}

TEST(Universe, GliderMovesAndWrapsAroundTorus) {
    const Field start = makeField(6, 6, {
        {1, 0},
        {2, 1},
        {0, 2}, {1, 2}, {2, 2}
    });

    Universe universe("glider", Rule(), start);

    universe.tick(4);

    EXPECT_TRUE(universe.field() == makeField(6, 6, {
        {2, 1},
        {3, 2},
        {1, 3}, {2, 3}, {3, 3}
    }));

    universe.tick(20);

    EXPECT_TRUE(universe.field() == start);
    EXPECT_EQ(universe.iteration(), 24);
}

TEST(Universe, OtherRulesWork) {
    Universe seeds(
        "seeds",
        Rule::parse("B2/S"),
        makeField(7, 7, {{2, 2}, {3, 2}})
    );

    seeds.tick();

    EXPECT_TRUE(seeds.field() == makeField(7, 7, {
        {2, 1}, {3, 1},
        {2, 3}, {3, 3}
    }));

    const Cells cells = {
        {1, 1}, {2, 2}, {6, 6}
    };

    Universe immortal(
        "immortal",
        Rule::parse("B3/S012345678"),
        makeField(8, 8, cells)
    );

    immortal.tick(10);

    for (const auto& cell : cells) {
        EXPECT_TRUE(
            immortal.field().get(cell.first, cell.second)
        );
    }
}

TEST(Universe, NegativeTickThrows) {
    Universe universe("test", Rule(), Field(3, 3));

    EXPECT_THROW(universe.tick(-1), std::invalid_argument);
}

TEST(Universe, GosperGunGrowsByOneGliderPerPeriod) {
    Universe universe = Presets::defaultUniverse();

    EXPECT_EQ(universe.field().liveCount(), 36);

    universe.tick(30);

    EXPECT_EQ(universe.field().liveCount(), 41);
}


TEST(LifeFormat, ReadsValidFile) {
    const auto result = readText(
        "#Life 1.06\n"
        "#N Test\n"
        "#R B36/S23\n"
        "#S 5 4\n"
        "1 2\n"
        "3 0\n"
    );

    EXPECT_TRUE(result.warnings.empty());
    EXPECT_EQ(result.universe.name(), "Test");
    EXPECT_EQ(result.universe.rule().toString(), "B36/S23");

    EXPECT_TRUE(result.universe.field() == makeField(5, 4, {
        {1, 2}, {3, 0}
    }));
}

TEST(LifeFormat, NonCriticalProblemsGiveWarnings) {
    const auto missing = readText("#Life 1.06\n1 1\n");

    EXPECT_EQ(missing.warnings.size(), 3u);

    const auto result = readText(
        "#Life 1.06\n"
        "#N Test\n"
        "#R B3/S23\n"
        "#S 5 5\n"
        "1 1\n"
        "1 1\n"
        "9 9\n"
    );

    ASSERT_EQ(result.warnings.size(), 2u);

    EXPECT_TRUE(contains(result.warnings[0], "twice"));
    EXPECT_TRUE(contains(result.warnings[1], "outside"));
    EXPECT_EQ(result.universe.field().liveCount(), 1);
}

TEST(LifeFormat, CriticalProblemsThrow) {
    EXPECT_THROW(readText(""), LifeFormatError);
    EXPECT_THROW(readText("#Life 1.05\n"), LifeFormatError);

    EXPECT_THROW(
        readText("#Life 1.06\n#R B9/S23\n"),
        LifeFormatError
    );

    EXPECT_THROW(
        readText("#Life 1.06\n1 2 3\n"),
        LifeFormatError
    );

    EXPECT_THROW(
        LifeReader::readFile("/nonexistent_dir/x.life"),
        LifeFormatError
    );

    try {
        readText("#Life 1.06\n#N Test\nfoo\n");
        FAIL() << "Expected LifeFormatError";
    } catch (const LifeFormatError& e) {
        EXPECT_TRUE(contains(e.what(), "Line 3"));
    }
}

TEST(LifeFormat, WriteThenReadGivesSameUniverse) {
    const Universe original(
        "My universe",
        Rule::parse("B36/S23"),
        makeField(6, 5, {
            {0, 0}, {5, 4}, {2, 3}
        })
    );

    std::ostringstream out;

    LifeWriter::write(original, out);

    const auto result = readText(out.str());

    EXPECT_TRUE(result.warnings.empty());
    EXPECT_EQ(result.universe.name(), original.name());
    EXPECT_TRUE(result.universe.rule() == original.rule());
    EXPECT_TRUE(result.universe.field() == original.field());
}


TEST(CommandParser, ParsesCommands) {
    auto tick = CommandParser::parse("tick");
    EXPECT_EQ(tick->type(), CommandType::Tick);

    auto tickFive = CommandParser::parse("t 5");
    EXPECT_EQ(tickFive->type(), CommandType::Tick);

    auto* tickCommand = dynamic_cast<TickCommand*>(tickFive.get());
    ASSERT_NE(tickCommand, nullptr);
    EXPECT_EQ(tickCommand->ticks(), 5);

    auto dump = CommandParser::parse("dump a.life");
    EXPECT_EQ(dump->type(), CommandType::Dump);

    auto* dumpCommand = dynamic_cast<DumpCommand*>(dump.get());
    ASSERT_NE(dumpCommand, nullptr);
    EXPECT_EQ(dumpCommand->filename(), "a.life");

    EXPECT_EQ(CommandParser::parse("help")->type(), CommandType::Help);
    EXPECT_EQ(CommandParser::parse("exit")->type(), CommandType::Exit);
    EXPECT_EQ(CommandParser::parse("   ")->type(), CommandType::Empty);
}

TEST(CommandParser, ReportsBadInput) {
    const std::vector<std::string> badLines = {
        "tick 0",
        "tick abc",
        "tick 1 2",
        "dump",
        "dump a.life extra",
        "help extra",
        "exit extra"
    };

    for (const auto& line : badLines) {
        auto command = CommandParser::parse(line);

        EXPECT_EQ(command->type(), CommandType::Invalid) << line;

        auto* errorCommand = dynamic_cast<ErrorCommand*>(command.get());
        ASSERT_NE(errorCommand, nullptr) << line;
        EXPECT_FALSE(errorCommand->error().empty()) << line;
    }

    EXPECT_EQ(
        CommandParser::parse("jump")->type(),
        CommandType::Unknown
    );
}


TEST(Options, ParsesModes) {
    const auto game = OptionsParser::parse({"in.life"});

    EXPECT_EQ(game.inputFile, "in.life");
    EXPECT_FALSE(game.isOffline());

    const auto offline = OptionsParser::parse({
        "in.life", "-i", "10", "-o", "out.life"
    });

    EXPECT_TRUE(offline.isOffline());
    ASSERT_TRUE(offline.iterations.has_value());
    EXPECT_EQ(*offline.iterations, 10);
    EXPECT_EQ(offline.outputFile, "out.life");

    const auto longForm = OptionsParser::parse({
        "--iterations=5", "--output=o.life", "f.life"
    });

    ASSERT_TRUE(longForm.iterations.has_value());
    EXPECT_EQ(*longForm.iterations, 5);
    EXPECT_EQ(longForm.outputFile, "o.life");
}

TEST(Options, RejectsBadArguments) {
    EXPECT_THROW(
        OptionsParser::parse({"f", "-i", "abc", "-o", "o"}),
        std::invalid_argument
    );

    EXPECT_THROW(
        OptionsParser::parse({"f", "-i", "5"}),
        std::invalid_argument
    );

    EXPECT_THROW(
        OptionsParser::parse({"f", "-o", "o"}),
        std::invalid_argument
    );

    EXPECT_THROW(
        OptionsParser::parse({"--bogus"}),
        std::invalid_argument
    );
}


TEST(Game, TickAndExit) {
    std::istringstream in(
        "t 3\n"
        "foo\n"
        "exit\n"
        "tick\n"
    );

    std::ostringstream out;

    Game game(
        Universe(
            "blinker",
            Rule(),
            makeField(5, 5, {
                {1, 2}, {2, 2}, {3, 2}
            })
        ),
        in,
        out
    );

    game.run();

    const std::string output = out.str();

    EXPECT_TRUE(contains(output, "Iteration: 3"));
    EXPECT_TRUE(contains(output, "Unknown command"));
    EXPECT_TRUE(contains(output, "Commands:"));
    EXPECT_FALSE(contains(output, "Iteration: 4"));
}


TEST(Game, OfflineModeCalculatesAndSavesResult) {
    std::istringstream in;
    std::ostringstream out;

    Game game(
        Universe(
            "blinker",
            Rule(),
            makeField(5, 5, {
                {1, 2}, {2, 2}, {3, 2}
            })
        ),
        in,
        out
    );

    const std::string path = "offline_test.life";

    game.runOffline(2, path);

    const auto result = LifeReader::readFile(path);

    EXPECT_EQ(result.universe.name(), "blinker");
    EXPECT_TRUE(result.universe.field() == makeField(5, 5, {
        {1, 2}, {2, 2}, {3, 2}
    }));

    EXPECT_TRUE(
        contains(out.str(), "Calculated 2 iteration(s)")
    );

    std::remove(path.c_str());
}
