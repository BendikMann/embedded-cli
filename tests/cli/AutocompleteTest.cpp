#include "CliWrapper.h"
#include "CliBuilder.h"

#include <catch2/catch_test_macros.hpp>


TEST_CASE("CLI. Autocomplete enabled", "[cli]") {
    CliWrapper cli = CliBuilder().build();

    cli.addBinding("get");
    cli.addBinding("set");
    cli.addBinding("get-new");
    cli.addBinding("reset-first");
    cli.addBinding("reset-second");

    SECTION("Autocomplete when single candidate") {
        cli.send("s\t");
        cli.process();

        auto displayed = cli.getDisplay();

        REQUIRE(displayed.lines.size() == 1);
        REQUIRE(displayed.lines[0] == "> set");
        REQUIRE(displayed.cursorColumn == 6);
    }

    SECTION("Submit autocompleted command") {
        cli.sendLine("s\t");
        cli.process();

        REQUIRE(!cli.getCalledBindings().empty());
        REQUIRE(cli.getCalledBindings().back().name == "set");
    }

    SECTION("Submit autocompleted command when multiple candidates") {
        cli.sendLine("g\t");
        cli.process();

        REQUIRE(!cli.getCalledBindings().empty());
        REQUIRE(cli.getCalledBindings().back().name == "get");
    }

    SECTION("Autocomplete help command") {
        cli.send("h\t");
        cli.process();

        auto displayed = cli.getDisplay();

        REQUIRE(displayed.lines.size() == 1);
        REQUIRE(displayed.lines[0] == "> help");
        REQUIRE(displayed.cursorColumn == 7);
    }

    SECTION("Autocomplete when multiple candidates with common prefix") {
        cli.send("g\t");
        cli.process();

        auto displayed = cli.getDisplay();

        REQUIRE(displayed.lines.size() == 1);
        REQUIRE(displayed.lines[0] == "> get");
        REQUIRE(displayed.cursorColumn == 5);
    }

    SECTION("Autocomplete when multiple candidates with common prefix and not common suffix") {
        cli.send("r\t");
        cli.process();

        auto displayed = cli.getDisplay();

        REQUIRE(displayed.lines.size() == 1);
        REQUIRE(displayed.lines[0] == "> reset-");
        REQUIRE(displayed.cursorColumn == 8);
    }

    SECTION("Autocomplete when multiple candidates and one is help") {
        cli.addBinding("hello");

        cli.send("hel\t");
        cli.process();

        auto displayed = cli.getDisplay();

        REQUIRE(displayed.lines.size() == 3);
        REQUIRE(displayed.lines[0] == "help");
        REQUIRE(displayed.lines[1] == "hello");
        REQUIRE(displayed.lines[2] == "> hel");
        REQUIRE(displayed.cursorColumn == 5);
    }

    SECTION("Autocomplete when multiple candidates without common prefix") {
        cli.send("get\t");
        cli.process();

        auto displayed = cli.getDisplay();

        REQUIRE(displayed.lines.size() == 3);
        REQUIRE(displayed.lines[0] == "get");
        REQUIRE(displayed.lines[1] == "get-new");
        REQUIRE(displayed.lines[2] == "> get");
        REQUIRE(displayed.cursorColumn == 5);
    }

    SECTION("Autocomplete when no candidates") {
        cli.send("m\t");
        cli.process();

        auto displayed = cli.getDisplay();

        REQUIRE(displayed.lines.size() == 1);
        REQUIRE(displayed.lines[0] == "> m");
        REQUIRE(displayed.cursorColumn == 3);
    }

    SECTION("Autocomplete when inside of input has been modified") {
        cli.send("res");
        cli.sendLine("\x1B[D\x1B[D"); // Move left two characters
        cli.process();

        auto displayed = cli.getDisplay();

        REQUIRE(displayed.lines.size() == 2);
        REQUIRE(displayed.lines[0] == "> reset-");
    }

    SECTION("Live autocomplete when no candidates") {
        cli.send("m");
        cli.process();

        auto displayed = cli.getDisplay();

        REQUIRE(displayed.lines.size() == 1);
        REQUIRE(displayed.lines[0] == "> m");
        REQUIRE(displayed.cursorColumn == 3);
    }

    SECTION("Live autocomplete when more then one candidate") {
        cli.send("r");
        cli.process();

        auto displayed = cli.getDisplay();

        REQUIRE(displayed.lines.size() == 1);
        REQUIRE(displayed.lines[0] == "> reset-");
        REQUIRE(displayed.cursorColumn == 3);
    }

    SECTION("Live autocomplete one candidate") {
        cli.send("s");
        cli.process();

        auto displayed = cli.getDisplay();

        REQUIRE(displayed.lines.size() == 1);
        REQUIRE(displayed.lines[0] == "> set");
        REQUIRE(displayed.cursorColumn == 3);
    }

    SECTION("Live autocomplete when input changed to longer command") {
        cli.send("s");
        cli.process();
        cli.send("\br");
        cli.process();

        auto displayed = cli.getDisplay();

        REQUIRE(displayed.lines.size() == 1);
        REQUIRE(displayed.lines[0] == "> reset-");
        REQUIRE(displayed.cursorColumn == 3);
    }

    SECTION("Live autocomplete when input changed to shorter command") {
        cli.send("r");
        cli.process();
        cli.send("\bs");
        cli.process();

        auto displayed = cli.getDisplay();

        REQUIRE(displayed.lines.size() == 1);
        REQUIRE(displayed.lines[0] == "> set");
        REQUIRE(displayed.cursorColumn == 3);
    }

    SECTION("Live autocomplete when input changed to no autocompletion") {
        cli.send("r");
        cli.process();
        cli.send("\bm");
        cli.process();

        auto displayed = cli.getDisplay();

        REQUIRE(displayed.lines.size() == 1);
        REQUIRE(displayed.lines[0] == "> m");
        REQUIRE(displayed.cursorColumn == 3);
    }

    SECTION("Submit command with live autocompletion submits full command") {
        cli.sendLine("s");
        cli.process();

        REQUIRE(cli.getReceivedCommands().empty());
        REQUIRE(!cli.getCalledBindings().empty());
        REQUIRE(cli.getCalledBindings().back().name == "set");
    }
}

TEST_CASE("CLI. Autocomplete disabled", "[cli]") {
    CliWrapper cli = CliBuilder()
            .autocomplete(false)
            .build();

    cli.addBinding("set");

    SECTION("Live autocomplete disabled") {
        cli.send("s");
        cli.process();

        auto displayed = cli.getDisplay();

        REQUIRE(displayed.lines.size() == 1);
        REQUIRE(displayed.lines[0] == "> s");
        REQUIRE(displayed.cursorColumn == 3);

        cli.send("\t");
        cli.process();

        displayed = cli.getDisplay();

        REQUIRE(displayed.lines.size() == 1);
        REQUIRE(displayed.lines[0] == "> set");
        REQUIRE(displayed.cursorColumn == 6);
    }
}

TEST_CASE("CLI. Autocomplete of long commands", "[cli]") {
    CliWrapper cli = CliBuilder().build();

    // two chars in cmd buffer are reserved for command ending
    size_t maxCmdSize = embeddedCliDefaultConfig()->cmdBufferSize - 2u;

    SECTION("Command that doesn't fit into cmd buffer is not autocompleted") {
        cli.addBinding(std::string(maxCmdSize + 10, 'a'));

        cli.send("a\t");
        cli.process();

        auto displayed = cli.getDisplay();

        REQUIRE(displayed.lines.size() == 1);
        REQUIRE(displayed.cursorColumn == 3);

        cli.sendLine("");
        cli.process();

        REQUIRE(cli.getCalledBindings().empty());
        REQUIRE(cli.getReceivedCommands().size() == 1);
        REQUIRE(cli.getReceivedCommands().back().name == "a");
    }

    SECTION("Common prefix that doesn't fit into cmd buffer is not autocompleted") {
        cli.addBinding(std::string(maxCmdSize + 10, 'a') + "1");
        cli.addBinding(std::string(maxCmdSize + 10, 'a') + "2");

        cli.send("a\t");
        cli.process();

        auto displayed = cli.getDisplay();

        REQUIRE(displayed.lines.size() == 1);
        REQUIRE(displayed.cursorColumn == 3);

        cli.sendLine("");
        cli.process();

        REQUIRE(cli.getCalledBindings().empty());
        REQUIRE(cli.getReceivedCommands().size() == 1);
        REQUIRE(cli.getReceivedCommands().back().name == "a");
    }

    SECTION("Longest command that fits with trailing space is autocompleted") {
        std::string name(maxCmdSize - 1, 'a');
        cli.addBinding(name);

        cli.send("a\t");
        cli.process();

        auto displayed = cli.getDisplay();

        REQUIRE(displayed.lines.size() == 1);
        REQUIRE(displayed.lines[0] == "> " + name);
        REQUIRE(displayed.cursorColumn == 2 + name.size() + 1);

        cli.sendLine("");
        cli.process();

        REQUIRE(cli.getReceivedCommands().empty());
        REQUIRE(cli.getCalledBindings().size() == 1);
        REQUIRE(cli.getCalledBindings().back().name == name);
    }

    SECTION("Command of max size is executed when entered in full") {
        std::string name(maxCmdSize, 'a');
        cli.addBinding(name);

        // Split command into two to prevent getting the fifo full
        cli.send(name.substr(0, name.size() / 2));
        cli.process();
        cli.sendLine(name.substr(name.size() / 2));
        cli.process();

        REQUIRE(cli.getReceivedCommands().empty());
        REQUIRE(cli.getCalledBindings().size() == 1);
        REQUIRE(cli.getCalledBindings().back().name == name);

        // bindings are stored right after cmd buffer,
        // make sure they are still intact
        cli.sendLine("help");
        cli.process();

        REQUIRE(cli.getReceivedCommands().empty());
        REQUIRE(cli.getRawOutput().find("Print list of commands") != std::string::npos);
    }
}
