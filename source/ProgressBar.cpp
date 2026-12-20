#include "ProgressBar.hpp"

#include "Report.hpp"

#include <algorithm>

#if __has_include(<sys/ioctl.h>) && __has_include(<unistd.h>)
#define PIGEON_PULSE_HAS_TERMINAL
#include <array>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <signal.h>
#include <sys/ioctl.h>
#include <unistd.h>
#endif

namespace PigeonPulse::detail {

std::string progressLine(std::size_t done, std::size_t total, std::size_t failed, std::string_view name,
                         std::size_t width) {
    constexpr std::size_t cCells = 20;
    const std::size_t filled = total == 0 ? cCells : std::min(cCells, done * cCells / total);
    std::string line = "[" + std::string(filled, '#') + std::string(cCells - filled, '-') + "] " + std::to_string(done)
                       + "/" + std::to_string(total) + ", " + std::to_string(failed) + " failed: " + std::string(name);
    // a control character would move the cursor
    std::ranges::replace_if(line, [](char c) { return static_cast<unsigned char>(c) < 0x20 || c == 0x7F; }, '?');
    if (line.size() > width) line.resize(width);
    return line;
}

#ifdef PIGEON_PULSE_HAS_TERMINAL

namespace {

// Signal handlers may only use simple data, so the bytes which restore the terminal are made in advance
std::array<char, 64> gRestore{};
volatile std::sig_atomic_t gRestoreLength = 0;

constexpr std::array cSignals{SIGHUP, SIGINT, SIGQUIT, SIGTERM, SIGABRT, SIGSEGV, SIGBUS, SIGFPE, SIGILL};
std::array<struct sigaction, cSignals.size()> gPrevious{};

/** @brief Give the terminal its full scroll region again and clear the status line. Async-signal-safe. */
void restoreTerminal() {
    const std::sig_atomic_t length = gRestoreLength;
    gRestoreLength = 0;
    if (length > 0) static_cast<void>(!write(STDOUT_FILENO, gRestore.data(), static_cast<std::size_t>(length)));
}

void onSignal(int signal) {
    restoreTerminal();
    // hand the signal to whoever had it before
    for (std::size_t i = 0; i < cSignals.size(); ++i) {
        if (cSignals[i] == signal) sigaction(signal, &gPrevious[i], nullptr);
    }
    raise(signal);
}

void installHandlers() {
    static const bool atExit = std::atexit(restoreTerminal) == 0;
    static_cast<void>(atExit);
    for (std::size_t i = 0; i < cSignals.size(); ++i) {
        sigaction(cSignals[i], nullptr, &gPrevious[i]);
        if (gPrevious[i].sa_handler == SIG_IGN) continue;
        struct sigaction action{};
        action.sa_handler = onSignal;
        sigemptyset(&action.sa_mask);
        sigaction(cSignals[i], &action, nullptr);
    }
}

void removeHandlers() {
    for (std::size_t i = 0; i < cSignals.size(); ++i) {
        sigaction(cSignals[i], &gPrevious[i], nullptr);
    }
}

bool terminalSize(int& rows, int& columns) {
    winsize size{};
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) != 0 || size.ws_row < 3 || size.ws_col < 2) return false;
    rows = size.ws_row;
    columns = size.ws_col;
    return true;
}

/** @brief Keep all rows but the last one for scrolling. The cursor stays where it is. */
void reserveLastRow(std::ostream& out, int rows) {
    // ESC 7 and ESC 8 save and restore the cursor, because setting the region moves it
    out << "\n\033[A\0337\033[1;" << rows - 1 << "r\0338" << std::flush;
    const int length = std::snprintf(gRestore.data(), gRestore.size(), "\0337\033[r\033[%d;1H\033[2K\0338", rows);
    gRestoreLength = length;
}

} // namespace

ProgressBar::ProgressBar(std::ostream& out, bool color) : mOut(out), mColor(color) {
    int columns = 0;
    if (!terminalSize(mRows, columns)) {
        mRows = 0;
        return;
    }
    installHandlers();
    reserveLastRow(mOut, mRows);
}

ProgressBar::~ProgressBar() {
    if (mRows == 0) return;
    mOut.flush();
    restoreTerminal();
    removeHandlers();
}

void ProgressBar::show(std::size_t done, std::size_t total, std::size_t failed, std::string_view name) {
    int rows = 0;
    int columns = 0;
    if (mRows == 0 || !terminalSize(rows, columns)) return;
    if (rows != mRows) {
        // the terminal was resized
        mRows = rows;
        reserveLastRow(mOut, mRows);
    }
    // one column less than the width, so that the line never wraps
    const std::string line = progressLine(done, total, failed, name, static_cast<std::size_t>(columns) - 1);
    mOut << "\0337\033[" << mRows << ";1H\033[2K" << paint(line, failed == 0 ? cGreen : cRed, mColor) << "\0338"
         << std::flush;
}

#else

ProgressBar::ProgressBar(std::ostream& out, bool color) : mOut(out), mColor(color) {}
ProgressBar::~ProgressBar() = default;
void ProgressBar::show(std::size_t, std::size_t, std::size_t, std::string_view) {}

#endif

} // namespace PigeonPulse::detail
