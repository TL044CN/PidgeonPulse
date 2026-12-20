#include "Runner.hpp"

#include "TestController.hpp"
#include "Version.hpp"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

#if __has_include(<unistd.h>)
#include <unistd.h>
#endif

namespace PigeonPulse {

namespace {

enum class Color {
    automatic,
    always,
    never
};

constexpr int cPassed = 0;
constexpr int cFailed = 1;
constexpr int cError = 2;

constexpr std::string_view cUsage = R"(Options:
  --filter <pattern>  Run only tests whose "collection.name" matches. * stands for any text,
                      ? for one character. Give the option again to add a pattern.
  --list              Print the names of the tests and do not run them.
  --junit <file>      Also write a JUnit XML report to the file.
  -v, --verbose       Also list passed tests, and show how long the tests took.
  --color <when>      Color the report: auto (default), always or never. auto colors only
                      in a terminal, and not if NO_COLOR is set or TERM is "dumb".
  --version           Print the version of PigeonPulse.
  --help              Print this text.
)";

struct Options {
    std::vector<std::string> filter;
    std::string junitFile;
    Color color = Color::automatic;
    bool verbose = false;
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

        if (name == "--filter" || name == "--junit" || name == "--color") {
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
            } else if (name == "--color") {
                if (value == "auto") {
                    options.color = Color::automatic;
                } else if (value == "always") {
                    options.color = Color::always;
                } else if (value == "never") {
                    options.color = Color::never;
                } else {
                    err << "Unknown value for --color: " << value << "\n";
                    return std::nullopt;
                }
            } else {
                options.junitFile = value;
            }
        } else if (argument == "-v" || argument == "--verbose") {
            options.verbose = true;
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

/** @brief Decide whether the report gets colors. Automatic colors need a terminal behind std::cout. */
bool useColor(Color color, const std::ostream& out) {
    if (color != Color::automatic) return color == Color::always;
#if __has_include(<unistd.h>)
    const char* noColor = std::getenv("NO_COLOR");
    const char* terminal = std::getenv("TERM");
    if (noColor != nullptr && *noColor != '\0') return false;
    if (terminal != nullptr && std::string_view(terminal) == "dumb") return false;
    return &out == &std::cout && isatty(STDOUT_FILENO) != 0;
#else
    static_cast<void>(out);
    return false;
#endif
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
    out << TestController::generateReport({.verbose = options->verbose, .color = useColor(options->color, out)});

    if (!options->junitFile.empty() && !writeFile(options->junitFile, TestController::generateJUnitReport())) {
        err << "Cannot write the JUnit report: " << options->junitFile << "\n";
        return cError;
    }
    return TestController::failedCount() == 0 ? cPassed : cFailed;
}

} // namespace PigeonPulse
