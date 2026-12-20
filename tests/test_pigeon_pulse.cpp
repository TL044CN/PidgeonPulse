#include "PigeonPulse.hpp"

#include <catch2/catch_test_macros.hpp>

#include <functional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using PigeonPulse::TestCollection;
using PigeonPulse::TestController;
using PigeonPulse::Testable;

namespace {

/** Testable whose stages are given by the test case, with the assertions made public */
struct Probe : Testable {
    using Testable::assert_any_throw;
    using Testable::assert_eq;
    using Testable::assert_false;
    using Testable::assert_ne;
    using Testable::assert_no_throw;
    using Testable::assert_throw;
    using Testable::assert_true;
    using Testable::fail;

    std::function<void(Probe&)> onSetup = [](Probe&) {};
    std::function<void(Probe&)> onRun = [](Probe&) {};
    std::function<void(Probe&)> onTeardown = [](Probe&) {};

    explicit Probe(std::string name = "probe"): Testable(std::move(name)) {}
    void setup() override { onSetup(*this); }
    void run() override { onRun(*this); }
    void teardown() override { onTeardown(*this); }
};

bool passes(std::function<void(Probe&)> body) {
    Probe probe;
    probe.onRun = std::move(body);
    probe();
    return probe.get_result();
}

void throwError() { throw std::runtime_error("boom"); }
void doNothing() {}

} // namespace

TEST_CASE("assertions decide the result", "[assert]") {
    CHECK(passes([](Probe& p) { p.assert_true(true); }));
    CHECK_FALSE(passes([](Probe& p) { p.assert_true(false); }));
    CHECK(passes([](Probe& p) { p.assert_false(false); }));
    CHECK_FALSE(passes([](Probe& p) { p.assert_false(true); }));
    CHECK(passes([](Probe& p) { p.assert_eq(1, 1); }));
    CHECK_FALSE(passes([](Probe& p) { p.assert_eq(1, 2); }));
    CHECK(passes([](Probe& p) { p.assert_ne(1, 2); }));
    CHECK_FALSE(passes([](Probe& p) { p.assert_ne(1, 1); }));
    CHECK(passes([](Probe& p) { p.assert_throw<std::runtime_error>(throwError); }));
    CHECK(passes([](Probe& p) { p.assert_throw<std::exception>(throwError); }));
    CHECK_FALSE(passes([](Probe& p) { p.assert_throw<std::logic_error>(throwError); }));
    CHECK(passes([](Probe& p) { p.assert_no_throw(doNothing); }));
    CHECK_FALSE(passes([](Probe& p) { p.assert_no_throw(throwError); }));
    CHECK(passes([](Probe& p) { p.assert_any_throw(throwError); }));
}

TEST_CASE("a missing exception is one fatal failure", "[assert]") {
    bool continued = false;
    Probe probe;
    SECTION("assert_throw") {
        probe.onRun = [&](Probe& p) {
            p.assert_throw<std::exception>(doNothing);
            continued = true;
        };
    }
    SECTION("assert_any_throw") {
        probe.onRun = [&](Probe& p) {
            p.assert_any_throw(doNothing);
            continued = true;
        };
    }
    probe();
    CHECK_FALSE(continued);
    CHECK_FALSE(probe.threw_exception());
    CHECK(probe.get_fail_infos().size() == 1);
}

TEST_CASE("fatal failures pass through surrounding assertions", "[assert]") {
    Probe probe;
    probe.onRun = [](Probe& p) { p.assert_no_throw([&] { p.assert_true(false); }); };
    probe();
    CHECK_FALSE(probe.threw_exception());
    CHECK(probe.get_fail_infos().size() == 1);
}

TEST_CASE("failures point at the calling code", "[assert]") {
    unsigned line = 0;
    Probe probe;
    probe.onRun = [&](Probe& p) {
        line = __LINE__ + 1;
        p.assert_eq(1, 2);
    };
    probe();
    const auto infos = probe.get_fail_infos();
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
    CHECK_FALSE(probe.get_result());
    CHECK(probe.get_fail_infos().size() == 2);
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
        probe.onSetup = [](Probe& p) { p.assert_true(false); };
        REQUIRE_NOTHROW(probe());
        CHECK_FALSE(ran);
        CHECK_FALSE(probe.get_result());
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

    CHECK_FALSE(probe.get_result());
    CHECK(probe.threw_exception());
}

TEST_CASE("running again discards the old result", "[testable]") {
    int runs = 0;
    Probe probe;
    probe.onRun = [&](Probe& p) { p.assert_true(++runs > 1); };
    probe();
    CHECK_FALSE(probe.get_result());
    probe();
    CHECK(probe.get_result());
    CHECK(probe.get_fail_infos().empty());
}

TEST_CASE("collections run each test once and in order", "[collection]") {
    std::vector<int> order;
    Probe first("first");
    Probe second("second");
    first.onRun = [&](Probe&) { order.push_back(1); };
    second.onRun = [&](Probe& p) {
        order.push_back(2);
        p.assert_true(false);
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
    CHECK_FALSE(probe.result_ready());
}

TEST_CASE("null tests are rejected", "[collection]") {
    TestCollection collection("null");
    CHECK_THROWS_AS(collection.addTest(nullptr), std::invalid_argument);
}

TEST_CASE("the controller counts failures of all collections", "[controller]") {
    static Probe failing("failing");
    failing.onRun = [](Probe& p) { p.assert_true(false); };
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
