#include "TestCollection.hpp"

#include "Report.hpp"

#include <algorithm>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace PigeonPulse {

TestCollection::TestCollection(std::string name) : mTestCollectionName(std::move(name)) {}

std::string TestCollection::createFailReport(Testable* test, const ReportOptions& options) {
    std::string report = "\t" + detail::paint("Test failed: " + test->getName(), detail::cRed, options.color);
    if (options.verbose) report += " (" + detail::milliseconds(test->getDuration().count()) + ")";
    report += "\n";

    for (const auto& failInfo : test->getFailInfos()) {
        for (const auto& line : detail::describeFailure(failInfo)) {
            report += "\t " + line + "\n";
        }
        report += "\n";
    }

    return report;
}

void TestCollection::addTest(Testable* test) {
    if (test == nullptr) {
        throw std::invalid_argument("Test must not be null");
    }
    mTests.push_back(test);
}

void TestCollection::addOwnedTest(std::unique_ptr<Testable> test) {
    addTest(test.get());
    mOwnedTests.push_back(std::move(test));
}

namespace {

/** @brief Match a text against a pattern, in which * stands for any text and ? for one character */
bool matches(std::string_view pattern, std::string_view text) {
    std::size_t p = 0;
    std::size_t t = 0;
    std::size_t star = std::string_view::npos;
    std::size_t retry = 0;
    while (t < text.size()) {
        if (p < pattern.size() && pattern[p] == '*') {
            star = p++;
            retry = t;
        } else if (p < pattern.size() && (pattern[p] == '?' || pattern[p] == text[t])) {
            ++p;
            ++t;
        } else if (star != std::string_view::npos) {
            p = star + 1;
            t = ++retry;
        } else {
            return false;
        }
    }
    while (p < pattern.size() && pattern[p] == '*') {
        ++p;
    }
    return p == pattern.size();
}

} // namespace

bool TestCollection::isSelected(const Testable& test) const {
    if (mFilter.empty()) return true;
    const std::string fullName = mTestCollectionName + "." + test.getName();
    return std::ranges::any_of(mFilter, [&](const std::string& pattern) { return matches(pattern, fullName); });
}

void TestCollection::setFilter(std::vector<std::string> patterns) { mFilter = std::move(patterns); }

std::vector<const Testable*> TestCollection::selectedTests() const {
    std::vector<const Testable*> selected;
    for (const auto* test : mTests) {
        if (isSelected(*test)) selected.push_back(test);
    }
    return selected;
}

void TestCollection::runTest(Testable& test, const std::string& collection, const TestListener& listener) {
    const std::string name = listener ? collection + "." + test.getName() : std::string();
    if (listener) listener(name, test, false);
    test();
    if (listener) listener(name, test, true);
}

void TestCollection::runTests(const TestListener& listener) {
    for (auto* test : mTests) {
        if (isSelected(*test) && !test->resultReady()) runTest(*test, mTestCollectionName, listener);
    }
}

void TestCollection::runAndReport(std::ostream& out, const ReportOptions& options, const TestListener& listener) {
    out << detail::paint("Test Collection: " + mTestCollectionName, detail::cBold, options.color) << "\n" << std::flush;

    std::size_t count = 0;
    double seconds = 0;
    for (auto* test : mTests) {
        if (!isSelected(*test)) continue;
        if (!test->resultReady()) runTest(*test, mTestCollectionName, listener);
        count++;
        seconds += test->getDuration().count();
        if (!test->getResult()) {
            out << createFailReport(test, options);
        } else if (options.verbose) {
            out << "\t" << detail::paint("Test passed: " + test->getName(), detail::cGreen, options.color) << " ("
                << detail::milliseconds(test->getDuration().count()) << ")\n";
        }
        out << std::flush;
    }

    const std::size_t failed = failedCount();
    out << detail::paint("Stats: failed " + std::to_string(failed) + " of " + std::to_string(count) + " tests",
                         failed == 0 ? detail::cGreen : detail::cRed, options.color);
    if (options.verbose) out << " (" << detail::milliseconds(seconds) << ")";
    out << "\n" << std::flush;
}

std::size_t TestCollection::failedCount() const {
    return static_cast<std::size_t>(std::ranges::count_if(
        selectedTests(), [](const Testable* test) { return test->resultReady() && !test->getResult(); }));
}

std::string TestCollection::generateReport(const ReportOptions& options) {
    std::ostringstream report;
    runAndReport(report, options);
    return report.str();
}

} // namespace PigeonPulse
