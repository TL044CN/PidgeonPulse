#include "Runner.hpp"

#include "ProgressBar.hpp"
#include "Report.hpp"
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

namespace Tern {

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
  --junit <file>      Also write a JUnit XML report to the file. Give the option again for more files.
  -v, --verbose       Also list passed tests, and show how long the tests took.
  --color <when>      Color the report: auto (default), always or never. auto colors only
                      in a terminal, and not if NO_COLOR is set or TERM is "dumb".
  --progress          Show the current test in the last row of the terminal.
  --simple            Plain text for pipes and logs: no colors, no progress bar, and the
                      report only after all tests ran.
  --version           Print the version of TernTest.
  --help              Print this text.
)";

struct Options {
    std::vector<std::string> filter;
    std::vector<std::string> junitFiles;
    Color color = Color::automatic;
    bool verbose = false;
    bool progress = false;
    bool simple = false;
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
                // a test can change the working directory before the report is written
                std::error_code failed;
                const auto absolute = std::filesystem::absolute(value, failed);
                options.junitFiles.push_back(failed ? value : absolute.string());
            }
        } else if (argument == "-v" || argument == "--verbose") {
            options.verbose = true;
        } else if (argument == "--progress") {
            options.progress = true;
        } else if (argument == "--simple") {
            options.simple = true;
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

/** @brief Whether the stream is std::cout and a terminal which understands escape sequences is behind it */
bool isTerminal(const std::ostream& out) {
#if __has_include(<unistd.h>)
    const char* terminal = std::getenv("TERM");
    if (terminal != nullptr && std::string_view(terminal) == "dumb") return false;
    return &out == &std::cout && isatty(STDOUT_FILENO) != 0;
#else
    static_cast<void>(out);
    return false;
#endif
}

/** @brief Decide whether the output gets colors */
bool useColor(const Options& options, const std::ostream& out) {
    if (options.simple) return false;
    if (options.color != Color::automatic) return options.color == Color::always;
    const char* noColor = std::getenv("NO_COLOR");
    return (noColor == nullptr || *noColor == '\0') && isTerminal(out);
}

/** @brief Run the selected tests and write the report while they run, with a progress bar in the last row */
void runWithProgress(std::size_t total, std::ostream& out, const ReportOptions& report) {
    detail::ProgressBar bar(out, report.color);
    std::size_t done = 0;
    std::size_t failed = 0;
    TestController::runAndReport(out, report, [&](const std::string& name, const Testable& test, bool finished) {
        if (finished) {
            done++;
            if (!test.getResult()) failed++;
        }
        bar.show(done, total, failed, name);
    });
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

/**
 * @brief Write the report of an unfinished run, which stays if the program ends before the tests are done
 *
 * Only a file is written. Text in a pipe or in /dev/stdout cannot be replaced by the real report later.
 * A failure is ignored here, writing the real report reports it.
 */
void writeUnfinishedReport(const std::filesystem::path& file) {
    std::error_code ignored;
    const auto type = std::filesystem::symlink_status(file, ignored).type();
    if (type == std::filesystem::file_type::regular || type == std::filesystem::file_type::not_found) {
        writeFile(file, detail::unfinishedReport());
    }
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
        out << "TernTest " << cProjectVersion.toString() << "\n";
        return cPassed;
    }

    if (!options->list) {
        for (const auto& file : options->junitFiles) {
            removeOldReport(file);
        }
    }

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

    for (const auto& file : options->junitFiles) {
        writeUnfinishedReport(file);
    }

    const ReportOptions report{.verbose = options->verbose, .color = useColor(*options, out)};
    if (options->simple) {
        // plain text for pipes and logs: the whole report at the end
        out << TestController::generateReport(report);
    } else if (options->progress && isTerminal(out)) {
        runWithProgress(names.size(), out, report);
    } else {
        TestController::runAndReport(out, report);
    }

    bool written = true;
    if (!options->junitFiles.empty()) {
        const std::string junit = TestController::generateJUnitReport();
        for (const auto& file : options->junitFiles) {
            if (writeFile(file, junit)) continue;
            err << "Cannot write the JUnit report: " << file << "\n";
            written = false;
        }
    }
    if (!written) return cError;
    return TestController::failedCount() == 0 ? cPassed : cFailed;
}

} // namespace Tern
