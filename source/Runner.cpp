#include "Runner.hpp"

#include "TestController.hpp"
#include "Version.hpp"

#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace PigeonPulse {

namespace {

constexpr int cPassed = 0;
constexpr int cFailed = 1;
constexpr int cError = 2;

constexpr std::string_view cUsage = R"(Options:
  --filter <pattern>  Run only tests whose "collection.name" matches. * stands for any text,
                      ? for one character. Give the option again to add a pattern.
  --list              Print the names of the tests and do not run them.
  --junit <file>      Also write a JUnit XML report to the file.
  --version           Print the version of PigeonPulse.
  --help              Print this text.
)";

struct Options {
    std::vector<std::string> filter;
    std::string junitFile;
    bool list = false;
    bool help = false;
    bool version = false;
};

/** @brief Read the arguments. Writes a message and returns nothing if they are wrong. */
std::optional<Options> parse(int argc, const char* const* argv, std::ostream& err) {
    Options options;
    for (int i = 1; i < argc; ++i) {
        const std::string_view argument = argv[i];
        const std::size_t equals = argument.find('=');
        const std::string_view name = argument.substr(0, equals);

        if (name == "--filter" || name == "--junit") {
            std::string value;
            if (equals != std::string_view::npos) {
                value = argument.substr(equals + 1);
            } else if (i + 1 < argc && !std::string_view(argv[i + 1]).starts_with("--")) {
                value = argv[++i];
            }
            if (value.empty()) {
                err << "Missing value for " << name << "\n";
                return std::nullopt;
            }
            if (name == "--filter") {
                options.filter.push_back(value);
            } else {
                options.junitFile = value;
            }
        } else if (argument == "--list") {
            options.list = true;
        } else if (argument == "--help") {
            options.help = true;
        } else if (argument == "--version") {
            options.version = true;
        } else {
            err << "Unknown argument: " << argument << "\n";
            return std::nullopt;
        }
    }
    return options;
}

/** @brief Delete the report of an earlier run, so that nobody takes it for the report of this run */
void removeOldReport(const std::filesystem::path& file) {
    std::error_code ignored; // writing the file later reports the problem
    if (std::filesystem::is_regular_file(file, ignored)) std::filesystem::remove(file, ignored);
}

bool writeFile(const std::filesystem::path& file, const std::string& content) {
    std::error_code ignored; // opening the file reports the problem
    if (file.has_parent_path()) std::filesystem::create_directories(file.parent_path(), ignored);
    std::ofstream stream(file, std::ios::binary);
    stream << content;
    stream.close();
    return !stream.fail();
}

} // namespace

int runMain(int argc, const char* const* argv, std::ostream& out, std::ostream& err) {
    const auto options = parse(argc, argv, err);
    if (!options) {
        err << cUsage;
        return cError;
    }
    if (options->help) {
        out << cUsage;
        return cPassed;
    }
    if (options->version) {
        out << "PigeonPulse " << cProjectVersion.toString() << "\n";
        return cPassed;
    }

    if (!options->list && !options->junitFile.empty()) removeOldReport(options->junitFile);

    TestController::setFilter(options->filter);
    const auto names = TestController::selectedTestNames();
    if (!options->filter.empty() && names.empty()) {
        err << "No test matches the filter\n";
        return cError;
    }
    if (options->list) {
        for (const auto& name : names) {
            out << name << "\n";
        }
        return cPassed;
    }

    TestController::runTests();
    out << TestController::generateReport();

    if (!options->junitFile.empty() && !writeFile(options->junitFile, TestController::generateJUnitReport())) {
        err << "Cannot write the JUnit report: " << options->junitFile << "\n";
        return cError;
    }
    return TestController::failedCount() == 0 ? cPassed : cFailed;
}

} // namespace PigeonPulse
