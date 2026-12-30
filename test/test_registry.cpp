#include <doctest/doctest.h>
#include <embedded_menu/registry.h>

using namespace emenu;

static bool handler_called = false;
static void test_handler(Cmd&) { handler_called = true; }
static void other_handler(Cmd&) {}

TEST_SUITE("Registry") {

TEST_CASE("add and find") {
    Registry<8> reg;
    auto r = reg.add("ping", {test_handler, "Echo a ping"});
    CHECK(r == Result::OK);
    CHECK(reg.count() == 1);

    const auto* e = reg.find("ping");
    REQUIRE(e != nullptr);
    CHECK(strcmp(e->name, "ping") == 0);
    CHECK(strcmp(e->help, "Echo a ping") == 0);
}

TEST_CASE("find by alias") {
    Registry<8> reg;
    REQUIRE(reg.add("power.ammeter", {test_handler, "Ammeter mode", "power", {"ammeter", "amm"}}) == Result::OK);
    CHECK(reg.find("ammeter") != nullptr);
    CHECK(reg.find("amm") != nullptr);
    CHECK(reg.find("power.ammeter") != nullptr);
}

TEST_CASE("find unknown returns nullptr") {
    Registry<8> reg;
    REQUIRE(reg.add("ping", {test_handler}) == Result::OK);
    CHECK(reg.find("unknown") == nullptr);
}

TEST_CASE("execute calls handler") {
    Registry<8> reg;
    REQUIRE(reg.add("ping", {test_handler}) == Result::OK);
    handler_called = false;

    BufferWriter<64> w;
    Cmd cmd(w);
    auto r = reg.execute("ping", cmd);
    CHECK(r == Result::OK);
    CHECK(handler_called);
}

TEST_CASE("execute not found") {
    Registry<8> reg;
    BufferWriter<64> w;
    Cmd cmd(w);
    CHECK(reg.execute("nope", cmd) == Result::NOT_FOUND);
}

TEST_CASE("table full") {
    Registry<2> reg;
    CHECK(reg.add("a", {test_handler}) == Result::OK);
    CHECK(reg.add("b", {other_handler}) == Result::OK);
    CHECK(reg.add("c", {test_handler}) == Result::TABLE_FULL);
}

TEST_CASE("duplicate") {
    Registry<8> reg;
    CHECK(reg.add("ping", {test_handler}) == Result::OK);
    CHECK(reg.add("ping", {other_handler}) == Result::DUPLICATE);
}

TEST_CASE("iteration") {
    Registry<8> reg;
    REQUIRE(reg.add("a", {test_handler}) == Result::OK);
    REQUIRE(reg.add("b", {other_handler}) == Result::OK);

    int count = 0;
    for (const auto& e : reg) {
        CHECK(e.valid());
        count++;
    }
    CHECK(count == 2);
}

TEST_CASE("find by group") {
    Registry<8> reg;
    REQUIRE(reg.add("power.ammeter", {test_handler, nullptr, "power"}) == Result::OK);
    REQUIRE(reg.add("power.voltmeter", {other_handler, nullptr, "power"}) == Result::OK);
    REQUIRE(reg.add("screen.brightness", {test_handler, nullptr, "screen"}) == Result::OK);

    const CommandEntry* results[8];
    size_t n = reg.find_by_group("power", results, 8);
    CHECK(n == 2);
}

}  // TEST_SUITE

TEST_SUITE("Registry from a command table") {

static const CommandDef commands[] = {
    {"ping", {test_handler, "Echo a ping"}},
    {"led",  {other_handler, "Control LED", "hw", {"l"}}},
    {"info", {other_handler, "Device info", "system"}},
};

TEST_CASE("the registry is sized from the table") {
    Registry reg(commands);
    static_assert(reg.capacity() == 3, "capacity is the table's size");
    CHECK(reg.count() == 3);
    CHECK(reg.status() == Result::OK);
}

TEST_CASE("every command in the table is registered") {
    Registry reg(commands);
    const auto* led = reg.find("l");
    REQUIRE(led != nullptr);
    CHECK(strcmp(led->name, "led") == 0);
    CHECK(strcmp(led->group, "hw") == 0);
    CHECK(reg.find("ping") != nullptr);
    CHECK(reg.find("info") != nullptr);
}

TEST_CASE("a table can fill a larger registry, leaving room for add()") {
    Registry<4> reg(commands);
    CHECK(reg.count() == 3);
    CHECK(reg.add("extra", {test_handler}) == Result::OK);
    CHECK(reg.status() == Result::OK);
}

TEST_CASE("status() reports a duplicate in the table") {
    static const CommandDef dupes[] = {
        {"ping", {test_handler}},
        {"ping", {other_handler}},
    };
    Registry reg(dupes);
    CHECK(reg.count() == 1);
    CHECK(reg.status() == Result::DUPLICATE);
}

TEST_CASE("status() reports an invalid entry in the table") {
    static const CommandDef invalid[] = {
        {"ping", {test_handler}},
        {"broken", {}},
    };
    Registry reg(invalid);
    CHECK(reg.count() == 1);
    CHECK(reg.status() == Result::INVALID_ARG);
}

TEST_CASE("status() keeps the first failure") {
    Registry<1> reg;
    CHECK(reg.add("a", {test_handler}) == Result::OK);
    CHECK(reg.add("a", {test_handler}) == Result::DUPLICATE);
    CHECK(reg.add("b", {test_handler}) == Result::TABLE_FULL);
    CHECK(reg.status() == Result::DUPLICATE);
}

}  // TEST_SUITE
