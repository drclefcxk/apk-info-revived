// Child-process helper: run a command line, capture its merged output - or run it in a
// console window of its own.
//
// Two features need this: the adb backend (devices, install, connect, pair) and the
// external install command the settings page can configure. The first runs every
// child to completion, which is why the UI calls it from a worker thread; the
// configurable command can also be given a terminal instead, when the user asked for a
// command that can be interacted with.
//
// There is deliberately no shell: the command line is handed to CreateProcessW as it
// is, so the first token is the program and the rest are its arguments. cmd.exe would
// be the only reason to do otherwise, and it cannot start in a UNC current directory
// (\\wsl.localhost\..., any network share) - while CreateProcessW has no such problem.
#pragma once

#include <string>
#include <vector>

namespace apkinfo::process {

struct Result {
    int exit_code = -1;
    std::string output;      // stdout and stderr merged, as the program printed them
    bool started = false;    // false when the process could not be created
    bool timed_out = false;
    std::string error;       // reason when started == false
};

// Quotes one argument for a Windows command line (CommandLineToArgvW rules): an
// argument is wrapped in quotes when it contains whitespace or a quote, and the
// backslashes in front of an embedded quote are doubled.
std::string quote_argument(const std::string& argument);

// Joins an executable and its arguments into one command line.
std::string build_command_line(const std::string& executable, const std::vector<std::string>& arguments);

// Runs `command_line` through CreateProcessW (no console window), captures stdout and
// stderr into `output`, and waits at most `timeout_ms` (0 = no limit; the child is
// killed when the timeout expires and timed_out is set).
//
// `working_directory` is the directory the child starts in; empty means "inherit". A
// UNC path is allowed here - that is the whole reason this is not a shell.
Result run(const std::string& command_line, int timeout_ms, const std::string& working_directory = std::string());

struct ConsoleResult {
    bool started = false;  // false when no step could be created at all
    int exit_code = -1;    // exit code of the last step that ran
    std::string error;     // reason when a step could not be started
};

// Runs `command_lines` one after another (the steps of an "&&" chain), each one started
// directly with CreateProcessW and given a console window of its own
// (CREATE_NEW_CONSOLE), and waits for each to finish - stopping at the first non-zero
// exit code, like run() does.
//
// Nothing is captured and no shell is involved: the child owns its console, so it reads
// the keyboard from that window and prints into it, which is what makes a command that
// asks questions usable - the opposite trade to run(), whose pipes would leave the child
// without a terminal to talk to. The window closes together with its process, so what
// the command printed is meant to be read while it runs.
//
// `working_directory` is the directory the children start in; empty means "inherit". A
// UNC path is allowed here for the same reason it is allowed in run(): no shell means
// nothing to choke on it.
ConsoleResult run_in_console(const std::vector<std::string>& command_lines,
                             const std::string& working_directory = std::string());

}  // namespace apkinfo::process
