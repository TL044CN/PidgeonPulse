#include "Report.hpp"

#include "Xml.hpp"

#include <algorithm>
#include <cstddef>
#include <ios>
#include <locale>
#include <ranges>
#include <sstream>

namespace Tern::detail {

namespace {

/** @brief Whether this failure is an exception that left the test, which JUnit calls an error */
bool isError(const Testable::FailInfo& failInfo) { return failInfo.exception && failInfo.location.line() == 0; }

std::string seconds(double value) {
    std::ostringstream stream;
    stream.imbue(std::locale::classic());
    stream.setf(std::ios::fixed);
    stream.precision(6);
    stream << value;
    return stream.str();
}

struct Totals {
    std::size_t tests = 0;
    std::size_t failures = 0;
    std::size_t errors = 0;
    double time = 0;

    void addTo(XmlElement& element) const {
        element.setAttribute("tests", std::to_string(tests));
        element.setAttribute("failures", std::to_string(failures));
        element.setAttribute("errors", std::to_string(errors));
        element.setAttribute("time", seconds(time));
    }
};

XmlElement testCase(const Testable& test, const std::string& collection, Totals& totals) {
    const double time = test.getDuration().count();
    XmlElement element("testcase");
    element.setAttribute("classname", collection);
    element.setAttribute("name", test.getName());
    element.setAttribute("time", seconds(time));
    totals.tests++;
    totals.time += time;
    if (test.getResult()) return element;

    const auto failInfos = test.getFailInfos();
    const bool hasError = std::ranges::any_of(failInfos, isError);
    (hasError ? totals.errors : totals.failures)++;

    std::string message;
    std::string details;
    for (const auto& failInfo : failInfos) {
        const auto lines = describeFailure(failInfo);
        for (const auto& line : lines) {
            details += line + "\n";
        }
        details += "\n";
        // the summary is the first line which is not the location, of a failure which fits the element
        const std::size_t summary = failInfo.location.line() != 0 ? 1 : 0;
        if (message.empty() && isError(failInfo) == hasError && lines.size() > summary) message = lines[summary];
    }

    XmlElement problem(hasError ? "error" : "failure");
    problem.setAttribute("message", message.empty() ? "the test failed" : message);
    problem.setText(details);
    element.addChild(std::move(problem));
    return element;
}

std::string document(const XmlElement& root) {
    return "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n" + root.toString();
}

} // namespace

std::vector<std::string> describeFailure(const Testable::FailInfo& failInfo) {
    std::vector<std::string> lines;
    if (failInfo.location.line() != 0) {
        lines.push_back(std::string("File: ") + failInfo.location.file_name() + ":"
                        + std::to_string(failInfo.location.line()));
    }
    if (!failInfo.message.empty()) {
        for (const auto line : std::views::split(failInfo.message, '\n')) {
            lines.emplace_back(line.begin(), line.end());
        }
    }
    if (failInfo.exception) {
        try {
            std::rethrow_exception(failInfo.exception);
        } catch (const std::exception& e) {
            lines.push_back(std::string("Exception: ") + e.what());
        } catch (...) {
            lines.push_back("Exception: Unknown exception");
        }
    }
    return lines;
}

std::string paint(std::string_view text, std::string_view code, bool color) {
    if (!color) return std::string(text);
    return "\033[" + std::string(code) + "m" + std::string(text) + "\033[0m";
}

std::string milliseconds(double seconds) {
    std::ostringstream stream;
    stream.imbue(std::locale::classic());
    stream.setf(std::ios::fixed);
    stream.precision(3);
    stream << seconds * 1000 << " ms";
    return stream.str();
}

std::string junitReport(const std::vector<std::unique_ptr<TestCollection>>& collections) {
    XmlElement root("testsuites");
    root.setAttribute("name", "TernTest");
    Totals all;
    std::vector<XmlElement> suites;
    for (const auto& collection : collections) {
        const auto tests = collection->selectedTests();
        if (tests.empty()) continue;

        Totals totals;
        std::vector<XmlElement> cases;
        for (const auto* test : tests) {
            cases.push_back(testCase(*test, collection->getName(), totals));
        }
        XmlElement suite("testsuite");
        suite.setAttribute("name", collection->getName());
        totals.addTo(suite);
        for (auto& element : cases) {
            suite.addChild(std::move(element));
        }
        suites.push_back(std::move(suite));

        all.tests += totals.tests;
        all.failures += totals.failures;
        all.errors += totals.errors;
        all.time += totals.time;
    }
    all.addTo(root);
    for (auto& suite : suites) {
        root.addChild(std::move(suite));
    }
    return document(root);
}

std::string unfinishedReport() {
    const Totals totals{.tests = 1, .errors = 1};

    XmlElement error("error");
    error.setAttribute("message", "the run did not finish");
    error.setText("The program ended before all tests ran, for example by a crash, a timeout or std::exit().\n");
    XmlElement element("testcase");
    element.setAttribute("classname", "TernTest");
    element.setAttribute("name", "unfinishedRun");
    element.setAttribute("time", seconds(0));
    element.addChild(std::move(error));

    XmlElement suite("testsuite");
    suite.setAttribute("name", "TernTest");
    totals.addTo(suite);
    suite.addChild(std::move(element));

    XmlElement root("testsuites");
    root.setAttribute("name", "TernTest");
    totals.addTo(root);
    root.addChild(std::move(suite));
    return document(root);
}

} // namespace Tern::detail
