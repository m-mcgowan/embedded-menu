// Built into its own executable with EMENU_USE_STD_FUNCTION defined, so
// handlers are std::function and can capture state.
//
// The library header comes first, as it would in firmware: anything that
// includes <functional> before it would hide a broken include in the library.
#include <embedded_menu/transport/json_serial.h>
#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>
#include <string.h>

using namespace emenu;

TEST_CASE("a handler can be a lambda that captures state") {
    int calls = 0;
    Registry<4> reg;
    REQUIRE(reg.add("count", {[&](Cmd& cmd) {
        calls++;
        cmd.reply("calls", calls);
    }, "Count calls"}) == Result::OK);

    BufferWriter<256> out;
    JsonSerial js(reg, out);
    js.process_line(R"({"cmd":"count"})");
    js.process_line(R"({"cmd":"count"})");

    CHECK(calls == 2);
    CHECK(strstr(out.str(), "\"calls\":2") != nullptr);
}

TEST_CASE("a command table can hold std::function handlers") {
    static const CommandDef commands[] = {
        {"ping", {[](Cmd& cmd) { cmd.reply("ok", true); }, "Echo a ping"}},
    };
    Registry reg(commands);
    CHECK(reg.status() == Result::OK);

    BufferWriter<256> out;
    JsonSerial js(reg, out);
    js.process_line(R"({"cmd":"ping"})");
    CHECK(strstr(out.str(), "\"ok\":true") != nullptr);
}
