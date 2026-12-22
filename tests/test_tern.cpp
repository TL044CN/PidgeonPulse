#include "ProgressBar.hpp"
#include "Tern.hpp"
#include "Xml.hpp"

#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

using Tern::Testable;
using Tern::TestCollection;
using Tern::TestController;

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
    TestController::setFilter({"a.*", "b.*"});

    TestController::runTests();

    CHECK(TestController::failedCount() == 1);
    CHECK(TestController::getTestCollection("a").failedCount() == 1);
    CHECK_THROWS_AS(TestController::getTestCollection("missing"), std::runtime_error);
    TestController::setFilter({});
}

TEST_CASE("the version is readable and part of the report", "[version]") {
    const Tern::Version version{4, 1, 3, "abc"};
    CHECK(version.toString() == "4.1.3");
    CHECK(TestController::generateReport().find(Tern::cProjectVersion.toString()) != std::string::npos);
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
    using Tern::detail::print;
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
    using Tern::detail::print;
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
    using Tern::detail::print;
    CHECK(print(shapes::Square{}) == "<unprintable shapes::Square>");
    const shapes::Circle circle;
    const shapes::Shape& shape = circle;
    CHECK(print(shape) == "<unprintable shapes::Circle>");
    CHECK(print(std::vector<shapes::Square>(2)) == "{<unprintable shapes::Square>, <unprintable shapes::Square>}");
}

TEST_CASE("XML text is escaped", "[xml]") {
    using Tern::detail::escapeXml;
    CHECK(escapeXml("a<b>&\"c'\n") == "a&lt;b&gt;&amp;\"c'\n");
    CHECK(escapeXml("\"\n\t\r", true) == "&quot;&#10;&#9;&#13;");
    CHECK(escapeXml("gr\xC3\xBC\xF0\x9F\x90\xA6") == "gr\xC3\xBC\xF0\x9F\x90\xA6");

    const std::string bad = "\xEF\xBF\xBD";
    CHECK(escapeXml(std::string_view("\0\x01", 2)) == bad + bad);
    CHECK(escapeXml("\xFF") == bad);
    CHECK(escapeXml("\xC3") == bad);                     // cut off
    CHECK(escapeXml("\xC0\xAF") == bad + bad);           // overlong
    CHECK(escapeXml("\xED\xA0\x80") == bad + bad + bad); // surrogate
    CHECK(escapeXml("\xEF\xBF\xBF") == bad + bad + bad); // not a character
}

TEST_CASE("XML elements are nested and closed", "[xml]") {
    Tern::detail::XmlElement root("a");
    Tern::detail::XmlElement child("b");
    child.setAttribute("key", "<");
    child.setText("&");
    root.addChild(child);
    root.addChild(Tern::detail::XmlElement("c"));
    CHECK(root.toString() == "<a>\n  <b key=\"&lt;\">&amp;</b>\n  <c/>\n</a>\n");
}

TEST_CASE("a filter decides which tests run and count", "[filter]") {
    std::vector<std::string> ran;
    Probe first("first");
    Probe second("second");
    first.onRun = [&](Probe&) { ran.push_back("first"); };
    second.onRun = [&](Probe& p) {
        ran.push_back("second");
        p.assertTrue(false);
    };
    TestCollection collection("group");
    collection.addTest(&first);
    collection.addTest(&second);

    auto [pattern, expected] = GENERATE(table<std::string, std::vector<std::string>>({
        {"group.first", {"first"}},
        {"group.*", {"first", "second"}},
        {"*s?cond", {"second"}},
        {"*o*n*", {"second"}},
        {"first", {}},
        {"group.first?", {}},
    }));
    collection.setFilter({pattern});
    const auto report = collection.generateReport();

    CHECK(ran == expected);
    CHECK(collection.selectedTests().size() == expected.size());
    CHECK(report.find("of " + std::to_string(expected.size()) + " tests") != std::string::npos);
}

TEST_CASE("the command line selects, lists and reports", "[runner]") {
    static Probe passing("passes");
    static Probe failing("fails");
    static Probe throwing("throws");
    failing.onRun = [](Probe& p) { p.assertEq(1, 2); };
    throwing.onRun = [](Probe&) { throwError(); };
    auto& collection = TestController::addTestCollection("cli");
    if (collection.selectedTests().empty()) {
        collection.addTest(&passing);
        collection.addTest(&failing);
        collection.addTest(&throwing);
    }

    std::ostringstream out;
    std::ostringstream err;
    const auto run = [&](std::vector<const char*> arguments) {
        arguments.insert(arguments.begin(), "tests");
        return Tern::runMain(static_cast<int>(arguments.size()), arguments.data(), out, err);
    };

    SECTION("list") {
        CHECK(run({"--list", "--filter=cli.pass*", "--filter", "cli.fails"}) == 0);
        CHECK(out.str() == "cli.passes\ncli.fails\n");
    }
    SECTION("exit codes follow the selected tests") {
        CHECK(run({"--filter", "cli.passes"}) == 0);
        CHECK(run({"--filter", "cli.*"}) == 1);
    }
    SECTION("wrong arguments") {
        CHECK(run({"--nonsense"}) == 2);
        CHECK(run({"--junit"}) == 2);
        CHECK(run({"--junit="}) == 2);
        CHECK(run({"--filter", "--list"}) == 2);
        CHECK(run({"--filter", "cli.nothing"}) == 2);
        CHECK(out.str().empty());
    }
    SECTION("help and version") {
        CHECK(run({"--help"}) == 0);
        CHECK(out.str().find("--junit <file>") != std::string::npos);
        CHECK(run({"--version"}) == 0);
        CHECK(out.str().find(Tern::cProjectVersion.toString()) != std::string::npos);
    }
    SECTION("JUnit file") {
        const auto directory = std::filesystem::temp_directory_path() / "tern_junit_test";
        const auto file = directory / "nested" / "report.xml";
        CHECK(run({"--filter", "cli.*", "--junit", file.string().c_str()}) == 1);
        std::stringstream xml;
        xml << std::ifstream(file).rdbuf();
        const std::string text = xml.str();
        CHECK(text.find("<testsuite name=\"cli\" tests=\"3\" failures=\"1\" errors=\"1\"") != std::string::npos);
        CHECK(text.find("<failure message=\"left: 1\">") != std::string::npos);
        CHECK(text.find("<error message=\"an exception left run()\">") != std::string::npos);
        std::filesystem::remove_all(directory);
    }
    SECTION("JUnit file which cannot be written") {
        const auto directory = std::filesystem::temp_directory_path().string();
        CHECK(run({"--filter", "cli.passes", "--junit", directory.c_str()}) == 2);
        CHECK(err.str().find("Cannot write") != std::string::npos);
    }
    TestController::setFilter({});
}

TEST_CASE("an error reports the message of the exception, not of an earlier assertion", "[runner]") {
    static Probe probe("broken"); // the controller keeps the pointer
    probe.onRun = [](Probe& p) { p.assertTrue(false); };
    probe.onTeardown = [](Probe&) { throwError(); };
    TestController::addTestCollection("errors").addTest(&probe);
    TestController::setFilter({"errors.*"});

    const auto xml = TestController::generateJUnitReport();

    CHECK(xml.find("<error message=\"an exception left teardown()\">") != std::string::npos);
    TestController::setFilter({});
}

TEST_CASE("a run without tests does not leave an old JUnit report", "[runner]") {
    const auto file = std::filesystem::temp_directory_path() / "tern_old_report.xml";
    std::ofstream(file) << "old";
    const std::string path = file.string();
    const char* arguments[] = {"tests", "--filter", "no.such.test", "--junit", path.c_str()};
    std::ostringstream out;
    std::ostringstream err;

    CHECK(Tern::runMain(5, arguments, out, err) == 2);
    CHECK_FALSE(std::filesystem::exists(file));
    TestController::setFilter({});
}

TEST_CASE("the verbose report lists passed tests and times", "[report]") {
    Probe good("good");
    Probe bad("bad");
    bad.onRun = [](Probe& p) { p.assertTrue(false); };
    TestCollection collection("verbose");
    collection.addTest(&good);
    collection.addTest(&bad);

    const auto plain = collection.generateReport();
    CHECK(plain.find("good") == std::string::npos);
    CHECK(plain.find(" ms)") == std::string::npos);
    CHECK(plain.find('\033') == std::string::npos);

    const auto verbose = collection.generateReport({.verbose = true});
    CHECK(verbose.find("\tTest passed: good (") != std::string::npos);
    CHECK(verbose.find("\tTest failed: bad (") != std::string::npos);
    CHECK(verbose.find("Stats: failed 1 of 2 tests (") != std::string::npos);
    CHECK(verbose.find('\033') == std::string::npos);

    const auto colored = collection.generateReport({.verbose = true, .color = true});
    CHECK(colored.find("\033[32mTest passed: good\033[0m") != std::string::npos);
    CHECK(colored.find("\033[31mTest failed: bad\033[0m") != std::string::npos);
    CHECK(colored.find("\033[31mStats: failed 1 of 2 tests\033[0m") != std::string::npos);
}

TEST_CASE("the command line controls detail and color", "[runner]") {
    static Probe probe("works");
    auto& collection = TestController::addTestCollection("flags");
    if (collection.selectedTests().empty()) collection.addTest(&probe);

    std::ostringstream out;
    std::ostringstream err;
    const auto run = [&](std::vector<const char*> arguments) {
        arguments.insert(arguments.begin(), {"tests", "--filter", "flags.*"});
        out.str("");
        return Tern::runMain(static_cast<int>(arguments.size()), arguments.data(), out, err);
    };
    const auto contains = [&](std::string_view text) { return out.str().find(text) != std::string::npos; };

    for (const char* verbose : {"-v", "--verbose"}) {
        CHECK(run({verbose}) == 0);
        CHECK(contains("Test passed: works ("));
        CHECK(contains("Total: failed 0 of 1 tests ("));
    }
    CHECK(run({}) == 0);
    CHECK_FALSE(contains("works"));
    CHECK_FALSE(contains("\033")); // a string stream is not a terminal
    CHECK(run({"--color=always"}) == 0);
    CHECK(contains("\033[32m"));
    CHECK(run({"--color", "never"}) == 0);
    CHECK_FALSE(contains("\033"));
    CHECK(run({"--color=sometimes"}) == 2);
    CHECK(run({"--color"}) == 2);
    TestController::setFilter({});
}

TEST_CASE("the progress line shows the state and fits the terminal", "[progress]") {
    using Tern::detail::progressLine;
    CHECK(progressLine(0, 4, 0, "a.b", 80) == "[--------------------] 0/4, 0 failed: a.b");
    CHECK(progressLine(2, 4, 1, "a.b", 80) == "[##########----------] 2/4, 1 failed: a.b");
    CHECK(progressLine(4, 4, 0, "a.b", 80) == "[####################] 4/4, 0 failed: a.b");
    CHECK(progressLine(0, 0, 0, "", 80).starts_with("[####################] 0/0"));
    CHECK(progressLine(2, 4, 0, "a.b", 10) == "[#########");
    CHECK(progressLine(0, 1, 0, "a\n\033b", 80).ends_with("a??b"));
}

TEST_CASE("a listener follows the tests", "[collection]") {
    Probe good("good");
    Probe bad("bad");
    bad.onRun = [](Probe& p) { p.assertTrue(false); };
    TestCollection collection("heard");
    collection.addTest(&good);
    collection.addTest(&bad);

    std::vector<std::string> events;
    collection.runTests([&](const std::string& name, const Testable& test, bool finished) {
        events.push_back(name + (finished ? (test.getResult() ? " passed" : " failed") : " starts"));
    });

    CHECK(
        events
        == std::vector<std::string>{"heard.good starts", "heard.good passed", "heard.bad starts", "heard.bad failed"});
}

TEST_CASE("simple output has no escape sequences", "[runner]") {
    static Probe probe("plain");
    auto& collection = TestController::addTestCollection("simple");
    if (collection.selectedTests().empty()) collection.addTest(&probe);
    const char* arguments[] = {"tests", "--filter", "simple.*", "--color=always", "--progress", "--simple", "-v"};
    std::ostringstream out;
    std::ostringstream err;

    CHECK(Tern::runMain(7, arguments, out, err) == 0);
    CHECK(out.str().find("Test passed: plain") != std::string::npos);
    CHECK(out.str().find('\033') == std::string::npos);
    TestController::setFilter({});
}

TEST_CASE("the report is written while the tests run", "[runner]") {
    static std::ostringstream* seen = nullptr;
    static std::string beforeSecond;
    static Probe first("one");
    static Probe second("two");
    second.onRun = [](Probe&) { beforeSecond = seen->str(); };
    auto& collection = TestController::addTestCollection("live");
    if (collection.selectedTests().empty()) {
        collection.addTest(&first);
        collection.addTest(&second);
    }

    std::ostringstream out;
    std::ostringstream err;
    seen = &out;
    const auto run = [&](std::vector<const char*> arguments) {
        arguments.insert(arguments.begin(), {"tests", "--filter", "live.*", "-v"});
        out.str("");
        beforeSecond.clear();
        return Tern::runMain(static_cast<int>(arguments.size()), arguments.data(), out, err);
    };

    CHECK(run({}) == 0);
    CHECK(beforeSecond.find("Test Collection: live") != std::string::npos);
    CHECK(beforeSecond.find("Test passed: one (") != std::string::npos);
    CHECK(beforeSecond.find("Test passed: two") == std::string::npos);
    const std::string live = out.str();

    // a test has a result after the first run, so the second run has to give the same text at once
    CHECK(run({"--simple"}) == 0);
    CHECK(beforeSecond.empty());
    CHECK(out.str().find("Test passed: two (") != std::string::npos);
    CHECK(out.str().substr(0, 20) == live.substr(0, 20));
    TestController::setFilter({});
}

TEST_CASE("the report which runs live is the report which generateReport makes", "[report]") {
    Probe good("good");
    Probe bad("bad");
    bad.onRun = [](Probe& p) { p.assertEq(1, 2); };
    TestCollection live("same");
    live.addTest(&good);
    live.addTest(&bad);
    std::ostringstream streamed;
    live.runAndReport(streamed, {.verbose = true});

    CHECK(live.generateReport({.verbose = true}) == streamed.str());
}

namespace {

std::string readFile(const std::filesystem::path& file) {
    std::stringstream content;
    content << std::ifstream(file, std::ios::binary).rdbuf();
    return content.str();
}

} // namespace

TEST_CASE("every --junit option writes its file", "[runner]") {
    static Probe probe("works");
    auto& collection = TestController::addTestCollection("files");
    if (collection.selectedTests().empty()) collection.addTest(&probe);

    const auto directory = std::filesystem::temp_directory_path() / "tern_two_reports";
    std::filesystem::remove_all(directory);
    const auto first = directory / "first.xml";
    const auto second = directory / "nested" / "second.xml";
    const std::string firstArgument = "--junit=" + first.string();
    const std::string secondPath = second.string();
    const char* arguments[] = {"tests", "--filter", "files.*", firstArgument.c_str(), "--junit", secondPath.c_str()};
    std::ostringstream out;
    std::ostringstream err;

    CHECK(Tern::runMain(6, arguments, out, err) == 0);
    CHECK(readFile(first).find("<testcase classname=\"files\" name=\"works\"") != std::string::npos);
    CHECK(readFile(first) == readFile(second));
    std::filesystem::remove_all(directory);
    TestController::setFilter({});
}

TEST_CASE("the JUnit file shows an error until the run is done", "[runner]") {
    static std::filesystem::path file;
    static std::string during;
    static Probe probe("reads");
    probe.onRun = [](Probe&) { during = readFile(file); };
    auto& collection = TestController::addTestCollection("unfinished");
    if (collection.selectedTests().empty()) collection.addTest(&probe);

    file = std::filesystem::temp_directory_path() / "tern_unfinished_report.xml";
    const std::string path = file.string();
    const char* arguments[] = {"tests", "--filter", "unfinished.*", "--junit", path.c_str()};
    std::ostringstream out;
    std::ostringstream err;

    CHECK(Tern::runMain(5, arguments, out, err) == 0);
    CHECK(during.find("tests=\"1\" failures=\"0\" errors=\"1\"") != std::string::npos);
    CHECK(during.find("<error message=\"the run did not finish\">") != std::string::npos);
    CHECK(during.ends_with("</testsuites>\n"));
    const std::string after = readFile(file);
    CHECK(after.find("<error") == std::string::npos);
    CHECK(after.find("name=\"reads\"") != std::string::npos);
    std::filesystem::remove(file);
    TestController::setFilter({});
}

TEST_CASE("a run without tests writes no unfinished report", "[runner]") {
    const auto file = std::filesystem::temp_directory_path() / "tern_no_report.xml";
    std::filesystem::remove(file);
    const std::string path = file.string();
    std::ostringstream out;
    std::ostringstream err;

    const char* listing[] = {"tests", "--list", "--junit", path.c_str()};
    CHECK(Tern::runMain(4, listing, out, err) == 0);
    CHECK_FALSE(std::filesystem::exists(file));

    const char* nothing[] = {"tests", "--filter", "no.such.test", "--junit", path.c_str()};
    CHECK(Tern::runMain(5, nothing, out, err) == 2);
    CHECK_FALSE(std::filesystem::exists(file));
    TestController::setFilter({});
}

TEST_CASE("a relative --junit path stays where the program started", "[runner]") {
    const auto start = std::filesystem::current_path();
    const auto directory = std::filesystem::temp_directory_path() / "tern_junit_relative_test";
    std::filesystem::remove_all(directory);
    std::filesystem::create_directories(directory / "elsewhere");
    std::filesystem::current_path(directory);
    static Probe probe("moves");
    probe.onRun = [](Probe&) { std::filesystem::current_path("elsewhere"); };
    auto& collection = TestController::addTestCollection("relative");
    if (collection.selectedTests().empty()) collection.addTest(&probe);

    const char* arguments[] = {"tests", "--filter", "relative.*", "--junit", "report.xml"};
    std::ostringstream out;
    std::ostringstream err;
    CHECK(Tern::runMain(5, arguments, out, err) == 0);
    std::filesystem::current_path(start);
    TestController::setFilter({});

    const std::string report = readFile(directory / "report.xml");
    CHECK(report.find("name=\"moves\"") != std::string::npos);
    CHECK(report.find("<error") == std::string::npos);
    CHECK_FALSE(std::filesystem::exists(directory / "elsewhere" / "report.xml"));
    std::filesystem::remove_all(directory);
}
