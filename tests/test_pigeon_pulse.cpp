#include "PigeonPulse.hpp"

#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include <catch2/catch_test_macros.hpp>

using PigeonPulse::Testable;
using PigeonPulse::TestCollection;
using PigeonPulse::TestController;

namespace {

/** Testable whose stages are given by the test case, with the assertions made public */
struct Probe : Testable {
    using Testable::assertAnyThrow;
    using Testable::assertEq;
    using Testable::assertFalse;
    using Testable::assertNe;
    using Testable::assertNoThrow;
    using Testable::assertThrow;
    using Testable::assertTrue;
    using Testable::fail;

    std::function<void(Probe&)> onSetup = [](Probe&) {};
    std::function<void(Probe&)> onRun = [](Probe&) {};
    std::function<void(Probe&)> onTeardown = [](Probe&) {};

    explicit Probe(std::string name = "probe") : Testable(std::move(name)) {}
    void setup() override { onSetup(*this); }
    void run() override { onRun(*this); }
    void teardown() override { onTeardown(*this); }
};

bool passes(std::function<void(Probe&)> body) {
    Probe probe;
    probe.onRun = std::move(body);
    probe();
    return probe.getResult();
}

void throwError() { throw std::runtime_error("boom"); }
void doNothing() {}

/** Test which uses the macros the way a user does */
struct MacroUser : Testable {
    std::function<void(MacroUser&)> body;
    explicit MacroUser(std::function<void(MacroUser&)> run) : Testable("macros"), body(std::move(run)) {}
    void run() override { body(*this); }

    void allPass() {
        const int value = 1;
        ASSERT_TRUE(value == 1);
        ASSERT_FALSE(value == 2);
        ASSERT_EQ(value, 1);
        ASSERT_NE(value, 2);
        ASSERT_THROW(throwError(), std::runtime_error);
        ASSERT_ANY_THROW(throwError());
        ASSERT_NO_THROW(doNothing());
    }
    void conditionFails() { ASSERT_TRUE(false); }
    void equalityFails() { ASSERT_EQ(1, 2); }
    void throwFails() { ASSERT_THROW(doNothing(), std::runtime_error); }
    void noThrowFails() { ASSERT_NO_THROW(throwError()); }
};

/** The macros have to work in a class template too */
template<typename T>
struct TemplateUser : Testable {
    TemplateUser() : Testable("template") {}
    void run() override { ASSERT_THROW(throw T{}, T); }
};

} // namespace

TEST_CASE("assertion macros call the assertions of the test", "[assert]") {
    for (auto [member, passes] : {std::pair{&MacroUser::allPass, true}, std::pair{&MacroUser::conditionFails, false},
                                  std::pair{&MacroUser::equalityFails, false}, std::pair{&MacroUser::throwFails, false},
                                  std::pair{&MacroUser::noThrowFails, false}}) {
        MacroUser test([member](MacroUser& self) { (self.*member)(); });
        test();
        CHECK(test.getResult() == passes);
    }
    TemplateUser<int> templated;
    templated();
    CHECK(templated.getResult());
}

TEST_CASE("assertions decide the result", "[assert]") {
    CHECK(passes([](Probe& p) { p.assertTrue(true); }));
    CHECK_FALSE(passes([](Probe& p) { p.assertTrue(false); }));
    CHECK(passes([](Probe& p) { p.assertFalse(false); }));
    CHECK_FALSE(passes([](Probe& p) { p.assertFalse(true); }));
    CHECK(passes([](Probe& p) { p.assertEq(1, 1); }));
    CHECK_FALSE(passes([](Probe& p) { p.assertEq(1, 2); }));
    CHECK(passes([](Probe& p) { p.assertNe(1, 2); }));
    CHECK_FALSE(passes([](Probe& p) { p.assertNe(1, 1); }));
    CHECK(passes([](Probe& p) { p.assertThrow<std::runtime_error>(throwError); }));
    CHECK(passes([](Probe& p) { p.assertThrow<std::exception>(throwError); }));
    CHECK_FALSE(passes([](Probe& p) { p.assertThrow<std::logic_error>(throwError); }));
    CHECK(passes([](Probe& p) { p.assertNoThrow(doNothing); }));
    CHECK_FALSE(passes([](Probe& p) { p.assertNoThrow(throwError); }));
    CHECK(passes([](Probe& p) { p.assertAnyThrow(throwError); }));
}

TEST_CASE("a missing exception is one fatal failure", "[assert]") {
    bool continued = false;
    Probe probe;
    SECTION("assertThrow") {
        probe.onRun = [&](Probe& p) {
            p.assertThrow<std::exception>(doNothing);
            continued = true;
        };
    }
    SECTION("assertAnyThrow") {
        probe.onRun = [&](Probe& p) {
            p.assertAnyThrow(doNothing);
            continued = true;
        };
    }
    probe();
    CHECK_FALSE(continued);
    CHECK_FALSE(probe.threwException());
    CHECK(probe.getFailInfos().size() == 1);
}

TEST_CASE("fatal failures pass through surrounding assertions", "[assert]") {
    Probe probe;
    probe.onRun = [](Probe& p) { p.assertNoThrow([&] { p.assertTrue(false); }); };
    probe();
    CHECK_FALSE(probe.threwException());
    CHECK(probe.getFailInfos().size() == 1);
}

TEST_CASE("failures point at the calling code", "[assert]") {
    unsigned line = 0;
    Probe probe;
    probe.onRun = [&](Probe& p) {
        line = __LINE__ + 1;
        p.assertEq(1, 2);
    };
    probe();
    const auto infos = probe.getFailInfos();
    REQUIRE(infos.size() == 1);
    CHECK(std::string_view(infos[0].location.file_name()) == __FILE__);
    CHECK(infos[0].location.line() == line);
}

TEST_CASE("a non fatal failure lets the test continue", "[assert]") {
    Probe probe;
    probe.onRun = [](Probe& p) {
        p.fail();
        p.fail();
    };
    probe();
    CHECK_FALSE(probe.getResult());
    CHECK(probe.getFailInfos().size() == 2);
}

TEST_CASE("exceptions from any stage are recorded", "[testable]") {
    bool ran = false;
    bool tornDown = false;
    Probe probe;
    probe.onRun = [&](Probe&) { ran = true; };
    probe.onTeardown = [&](Probe&) { tornDown = true; };

    SECTION("setup") {
        probe.onSetup = [](Probe&) { throwError(); };
        probe();
        CHECK_FALSE(ran);
        CHECK(tornDown);
    }
    SECTION("fatal assertion in setup") {
        probe.onSetup = [](Probe& p) { p.assertTrue(false); };
        REQUIRE_NOTHROW(probe());
        CHECK_FALSE(ran);
        CHECK_FALSE(probe.getResult());
        return;
    }
    SECTION("run") {
        probe.onRun = [](Probe&) { throw 42; };
        probe();
        CHECK(tornDown);
    }
    SECTION("teardown") {
        probe.onTeardown = [](Probe&) { throwError(); };
        probe();
    }

    CHECK_FALSE(probe.getResult());
    CHECK(probe.threwException());
}

TEST_CASE("running again discards the old result", "[testable]") {
    int runs = 0;
    Probe probe;
    probe.onRun = [&](Probe& p) { p.assertTrue(++runs > 1); };
    probe();
    CHECK_FALSE(probe.getResult());
    probe();
    CHECK(probe.getResult());
    CHECK(probe.getFailInfos().empty());
}

TEST_CASE("collections run each test once and in order", "[collection]") {
    std::vector<int> order;
    Probe first("first");
    Probe second("second");
    first.onRun = [&](Probe&) { order.push_back(1); };
    second.onRun = [&](Probe& p) {
        order.push_back(2);
        p.assertTrue(false);
    };

    TestCollection collection("ordered");
    collection.addTest(&first);
    collection.addTest(&second);
    CHECK(collection.failedCount() == 0);

    collection.runTests();
    const auto report = collection.generateReport();

    CHECK(order == std::vector{1, 2});
    CHECK(collection.failedCount() == 1);
    CHECK(report.find("Test failed: second") != std::string::npos);
    CHECK(report.find("failed 1 of 2 tests") != std::string::npos);
}

TEST_CASE("collections can be destroyed without running", "[collection]") {
    Probe probe;
    for (int i = 0; i < 100; ++i) {
        TestCollection empty("empty");
        TestCollection unrun("unrun");
        unrun.addTest(&probe);
    }
    CHECK_FALSE(probe.resultReady());
}

TEST_CASE("null tests are rejected", "[collection]") {
    TestCollection collection("null");
    CHECK_THROWS_AS(collection.addTest(nullptr), std::invalid_argument);
}

TEST_CASE("the controller counts failures of all collections", "[controller]") {
    static Probe failing("failing");
    failing.onRun = [](Probe& p) { p.assertTrue(false); };
    TestController::addTestCollection("a").addTest(&failing);
    TestController::addTestCollection("b");

    TestController::runTests();

    CHECK(TestController::failedCount() == 1);
    CHECK(TestController::getTestCollection("a").failedCount() == 1);
    CHECK_THROWS_AS(TestController::getTestCollection("missing"), std::runtime_error);
}

TEST_CASE("the version is readable and part of the report", "[version]") {
    const PigeonPulse::Version version{4, 1, 3, "abc"};
    CHECK(version.toString() == "4.1.3");
    CHECK(TestController::generateReport().find(PigeonPulse::cProjectVersion.toString()) != std::string::npos);
}

TEST_CASE("values of different types compare by meaning", "[assert]") {
    CHECK(passes([](Probe& p) { p.assertEq(std::vector<int>{1, 2, 3}.size(), 3); }));
    CHECK_FALSE(passes([](Probe& p) { p.assertEq(-1, 4294967295U); }));
    CHECK(passes([](Probe& p) { p.assertNe(-1, 4294967295U); }));
    CHECK(passes([](Probe& p) { p.assertEq(std::string("abc"), "abc"); }));
    const char first[] = "abc";
    const char* second = "abc";
    const char* null = nullptr;
    CHECK(passes([&](Probe& p) { p.assertEq(first, second); }));
    CHECK(passes([&](Probe& p) { p.assertEq(null, null); }));
    CHECK_FALSE(passes([&](Probe& p) { p.assertEq(null, second); }));
    CHECK_FALSE(passes([&](Probe& p) { p.assertEq(second, null); }));
}

TEST_CASE("values have a readable text", "[print]") {
    using PigeonPulse::detail::print;
    enum class Colour {
        red,
        green
    };
    struct Opaque {};
    const char* null = nullptr;
    CHECK(print(42) == "42");
    CHECK(print(true) == "true");
    CHECK(print('x') == "'x'");
    CHECK(print(static_cast<unsigned char>(7)) == "7");
    CHECK(print(std::string("a")) == "\"a\"");
    CHECK(print("a") == "\"a\"");
    CHECK(print(null) == "nullptr");
    CHECK(print(nullptr) == "nullptr");
    CHECK(print(0.1) == "0.10000000000000001");
    CHECK(print(Colour::green) == "1");
    CHECK(print(std::vector<std::string>{"a", "b"}) == "{\"a\", \"b\"}");
    CHECK(print(Opaque{}).starts_with("<unprintable "));
    CHECK(print(Opaque{}).find("Opaque") != std::string::npos);
}

TEST_CASE("the report shows the expression and both values", "[report]") {
    Probe probe("sizes");
    probe.onRun = [](Probe& p) {
        const std::vector<int> values{1, 2};
        p.assertEq(values.size(), 3, std::source_location::current(), "ASSERT_EQ(values.size(), 3)");
    };
    TestCollection collection("messages");
    collection.addTest(&probe);
    const auto report = collection.generateReport();
    CHECK(report.find("\t ASSERT_EQ(values.size(), 3)\n\t left: 2\n\t right: 3\n") != std::string::npos);
}

TEST_CASE("a collection name stands for one collection", "[controller]") {
    auto& first = TestController::addTestCollection("same");
    CHECK(&TestController::addTestCollection("same") == &first);
}

TEST_CASE("collections run the tests they own", "[collection]") {
    bool ran = false;
    auto probe = std::make_unique<Probe>();
    probe->onRun = [&](Probe&) { ran = true; };
    TestCollection collection("owner");
    collection.addOwnedTest(std::move(probe));
    collection.runTests();
    CHECK(ran);
    CHECK_THROWS_AS(collection.addOwnedTest(nullptr), std::invalid_argument);
}

TEST_CASE("a C string pointer compares with a literal", "[assert]") {
    const std::string text = "abc";
    CHECK(passes([&](Probe& p) { p.assertEq(text.c_str(), "abc"); }));
    CHECK(passes([&](Probe& p) { p.assertEq("abc", text.c_str()); }));
    CHECK(passes([&](Probe& p) { p.assertNe(text.c_str(), "abd"); }));
}

TEST_CASE("byte pointers are printed as addresses", "[print]") {
    using PigeonPulse::detail::print;
    const unsigned char bytes[] = {'h', 'i'};
    const unsigned char* pointer = bytes;
    const signed char* null = nullptr;
    CHECK(print(pointer).starts_with("0x"));
    CHECK(print(bytes) == print(pointer));
    CHECK(print(null) == "nullptr");
}

namespace shapes {
struct Shape { virtual ~Shape() = default; };
struct Circle : Shape {};
struct Square {};
} // namespace shapes

TEST_CASE("unprintable values show their type", "[print]") {
    using PigeonPulse::detail::print;
    CHECK(print(shapes::Square{}) == "<unprintable shapes::Square>");
    const shapes::Circle circle;
    const shapes::Shape& shape = circle;
    CHECK(print(shape) == "<unprintable shapes::Circle>");
    CHECK(print(std::vector<shapes::Square>(2)) == "{<unprintable shapes::Square>, <unprintable shapes::Square>}");
}
