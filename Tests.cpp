
#include <gtest/gtest.h>

#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#include <utility>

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
    Field f(w, h);
    for (const auto& c : alive) {
        f.set(c.first, c.second, true);
    }
    return f;
}

bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

LifeParseResult readText(const std::string& text) {
    std::istringstream in(text);
    return LifeReader::read(in);
}

}  // namespace

// ---------- Rule ----------

TEST(Rule, ParsesAndPrints) {
    const Rule r = Rule::parse("B36/S23");

    EXPECT_EQ(r.birth(), (std::set<int>{3, 6}));
    EXPECT_EQ(r.survival(), (std::set<int>{2, 3}));
    EXPECT_EQ(r.toString(), "B36/S23");
    EXPECT_EQ(Rule().toString(), "B3/S23");
    EXPECT_TRUE(Rule::parse("B2/S").survival().empty());
}

TEST(Rule, RejectsInvalidText) {
    for (const char* text : {"", "B3", "3/23", "B3S23", "B9/S23", "B3/S2x"}) {
        EXPECT_THROW(Rule::parse(text), std::invalid_argument) << text;
    }
}

TEST(Rule, NextState) {
    const Rule r = Rule::parse("B3/S23");

    EXPECT_TRUE(r.nextState(false, 3));   // рождение
    EXPECT_FALSE(r.nextState(false, 2));
    EXPECT_TRUE(r.nextState(true, 2));    // выживание
    EXPECT_TRUE(r.nextState(true, 3));
    EXPECT_FALSE(r.nextState(true, 1));   // одиночество
    EXPECT_FALSE(r.nextState(true, 4));   // перенаселение
}

// ---------- Field ----------

TEST(Field, SetGetAndBounds) {
    Field f(4, 3);

    EXPECT_FALSE(f.get(2, 1));

    f.set(2, 1, true);

    EXPECT_TRUE(f.get(2, 1));
    EXPECT_EQ(f.liveCount(), 1);

    EXPECT_THROW(f.get(4, 0), std::out_of_range);
    EXPECT_THROW(f.set(0, -1, true), std::out_of_range);
    EXPECT_THROW(Field(0, 5), std::invalid_argument);
}

// ---------- Universe ----------

TEST(Universe, CountsNeighborsAcrossEdges) {
    Field field = makeField(5, 4, {
        {4, 3},
        {4, 0},
        {0, 3}
    });

    Universe u("torus", Rule::parse("B3/S"), field);
    u.tick();

    // Клетка (0,0) рождается благодаря трём соседям,
    // расположенным через границы поля.
    EXPECT_TRUE(u.field().get(0, 0));
}

TEST(Universe, BlockIsStable) {
    const Field start = makeField(6, 6, {
        {1, 1}, {2, 1}, {1, 2}, {2, 2}
    });

    Universe u("block", Rule(), start);
    u.tick(5);

    EXPECT_TRUE(u.field() == start);
}

TEST(Universe, BlinkerOscillates) {
    Universe u("blinker", Rule(), makeField(5, 5, {
        {1, 2}, {2, 2}, {3, 2}
    }));

    u.tick();

    EXPECT_TRUE(u.field() == makeField(5, 5, {
        {2, 1}, {2, 2}, {2, 3}
    }));

    u.tick();

    EXPECT_TRUE(u.field() == makeField(5, 5, {
        {1, 2}, {2, 2}, {3, 2}
    }));
}

TEST(Universe, GliderMovesAndWrapsAroundTorus) {
    const Field start = makeField(6, 6, {
        {1, 0}, {2, 1}, {0, 2}, {1, 2}, {2, 2}
    });

    Universe u("glider", Rule(), start);

    u.tick(4);

    EXPECT_TRUE(u.field() == makeField(6, 6, {
        {2, 1}, {3, 2}, {1, 3}, {2, 3}, {3, 3}
    }));

    u.tick(20);

    EXPECT_TRUE(u.field() == start);
    EXPECT_EQ(u.iteration(), 24);
}

TEST(Universe, OtherRulesWork) {
    Universe seeds(
        "seeds",
        Rule::parse("B2/S"),
        makeField(7, 7, {{2, 2}, {3, 2}})
    );

    seeds.tick();

    EXPECT_TRUE(seeds.field() == makeField(7, 7, {
        {2, 1}, {3, 1}, {2, 3}, {3, 3}
    }));

    const Cells cells = {{1, 1}, {2, 2}, {6, 6}};

    Universe immortal(
        "immortal",
        Rule::parse("B3/S012345678"),
        makeField(8, 8, cells)
    );

    immortal.tick(10);

    for (const auto& c : cells) {
        EXPECT_TRUE(immortal.field().get(c.first, c.second));
    }
}

TEST(Universe, NegativeTickThrows) {
    Universe u("u", Rule(), Field(3, 3));

    EXPECT_THROW(u.tick(-1), std::invalid_argument);
}

TEST(Universe, GosperGunGrowsByOneGliderPerPeriod) {
    Universe u = Presets::defaultUniverse();

    EXPECT_EQ(u.field().liveCount(), 36);

    u.tick(30);

    EXPECT_EQ(u.field().liveCount(), 41);
}

// ---------- Чтение и запись файлов ----------

TEST(LifeFormat, ReadsValidFile) {
    const auto r = readText(
        "#Life 1.06\n"
        "#N Test\n"
        "#R B36/S23\n"
        "#S 5 4\n"
        "1 2\n"
        "3 0\n"
    );

    EXPECT_TRUE(r.warnings.empty());
    EXPECT_EQ(r.universe.name(), "Test");
    EXPECT_EQ(r.universe.rule().toString(), "B36/S23");

    EXPECT_TRUE(r.universe.field() == makeField(5, 4, {
        {1, 2}, {3, 0}
    }));
}

TEST(LifeFormat, NonCriticalProblemsGiveWarnings) {
    // Нет имени, правила и размера.
    EXPECT_EQ(readText("#Life 1.06\n1 1\n").warnings.size(), 3u);

    // Повтор клетки и клетка вне поля.
    const auto r = readText(
        "#Life 1.06\n"
        "#N a\n"
        "#R B3/S23\n"
        "#S 5 5\n"
        "1 1\n"
        "1 1\n"
        "9 9\n"
    );

    ASSERT_EQ(r.warnings.size(), 2u);
    EXPECT_TRUE(contains(r.warnings[0], "twice"));
    EXPECT_TRUE(contains(r.warnings[1], "outside"));
    EXPECT_EQ(r.universe.field().liveCount(), 1);
}

TEST(LifeFormat, CriticalProblemsThrow) {
    EXPECT_THROW(readText(""), LifeFormatError);
    EXPECT_THROW(readText("#Life 1.05\n"), LifeFormatError);
    EXPECT_THROW(readText("#Life 1.06\n#R B9/S23\n"), LifeFormatError);
    EXPECT_THROW(readText("#Life 1.06\n1 2 3\n"), LifeFormatError);

    EXPECT_THROW(
        LifeReader::readFile("/nonexistent_dir/x.life"),
        LifeFormatError
    );

    try {
        readText("#Life 1.06\n#N x\nfoo\n");
        FAIL() << "expected LifeFormatError";
    } catch (const LifeFormatError& e) {
        EXPECT_TRUE(contains(e.what(), "Line 3"));
    }
}

TEST(LifeFormat, WriteThenReadGivesSameUniverse) {
    const Universe original(
        "My universe",
        Rule::parse("B36/S23"),
        makeField(6, 5, {{0, 0}, {5, 4}, {2, 3}})
    );

    std::ostringstream out;

    LifeWriter::write(original, out);

    const auto r = readText(out.str());

    EXPECT_TRUE(r.warnings.empty());
    EXPECT_EQ(r.universe.name(), original.name());
    EXPECT_TRUE(r.universe.rule() == original.rule());
    EXPECT_TRUE(r.universe.field() == original.field());
}

// ---------- Команды ----------

TEST(CommandParser, ParsesCommands) {
    EXPECT_TRUE(CommandParser::parse("tick").type == CommandType::Tick);
    EXPECT_EQ(CommandParser::parse("tick").ticks, 1);
    EXPECT_EQ(CommandParser::parse("t 5").ticks, 5);
    EXPECT_EQ(CommandParser::parse("dump a.life").filename, "a.life");
    EXPECT_TRUE(CommandParser::parse("help").type == CommandType::Help);
    EXPECT_TRUE(CommandParser::parse("exit").type == CommandType::Exit);
    EXPECT_TRUE(CommandParser::parse("   ").type == CommandType::Empty);
}

TEST(CommandParser, ReportsBadInput) {
    for (const char* line : {"tick 0", "tick abc", "tick 1 2", "dump"}) {
        const Command c = CommandParser::parse(line);

        EXPECT_TRUE(c.type == CommandType::Invalid) << line;
        EXPECT_FALSE(c.error.empty()) << line;
    }

    EXPECT_TRUE(CommandParser::parse("jump").type == CommandType::Unknown);
}

// ---------- Параметры командной строки ----------

TEST(Options, ParsesModes) {
    const auto game = OptionsParser::parse({"in.life"});

    EXPECT_EQ(game.inputFile, "in.life");
    EXPECT_FALSE(game.isOffline());

    const auto offline = OptionsParser::parse({
        "in.life", "-i", "10", "-o", "out.life"
    });

    EXPECT_TRUE(offline.isOffline());
    EXPECT_EQ(*offline.iterations, 10);
    EXPECT_EQ(offline.outputFile, "out.life");

    const auto longForm = OptionsParser::parse({
        "--iterations=5", "--output=o.life", "f.life"
    });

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
    );  // нет -o

    EXPECT_THROW(
        OptionsParser::parse({"f", "-o", "o"}),
        std::invalid_argument
    );  // нет -i

    EXPECT_THROW(
        OptionsParser::parse({"--bogus"}),
        std::invalid_argument
    );
}

// ---------- Игровой цикл ----------

TEST(Game, TickAndExit) {
    std::istringstream in("t 3\nfoo\nexit\ntick\n");
    std::ostringstream out;

    Game game(
        Universe(
            "blinker",
            Rule(),
            makeField(5, 5, {{1, 2}, {2, 2}, {3, 2}})
        ),
        in,
        out
    );

    game.run();

    const std::string text = out.str();

    EXPECT_TRUE(contains(text, "Iteration: 3"));
    EXPECT_TRUE(contains(text, "Unknown command"));
    EXPECT_TRUE(contains(text, "Commands:"));
    EXPECT_FALSE(contains(text, "Iteration: 4"));
}
